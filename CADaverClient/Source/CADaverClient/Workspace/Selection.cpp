#include "CADaverClient/Workspace/Selection.h"
#include <cassert>
#include <functional>
#include <map>

Selection::Selection() {}

Selection::~Selection() {}

void Selection::select(const SelectionEntry& entry)
{
    entries.clear();
    entries.emplace(std::make_pair(entry.getContextRegionGuid(), entry.getTargetGuid()), entry);
    revision++;
}

void Selection::addSelection(const SelectionEntry& entry)
{
    std::pair<CADacomb::GUID, CADacomb::GUID> key(entry.getContextRegionGuid(), entry.getTargetGuid());
    auto                                      it = entries.find(key);
    if (it != entries.end())
    {
        it->second.merge(entry);
    }
    else
    {
        entries.emplace(key, entry);
    }
    revision++;
}

void Selection::removeSelection(const SelectionEntry& entry)
{
    std::pair<CADacomb::GUID, CADacomb::GUID> key(entry.getContextRegionGuid(), entry.getTargetGuid());
    auto                                      it = entries.find(key);
    if (it == entries.end())
    {
        return;
    }

    if (!entry.hasSubObjects() || !it->second.hasSubObjects())
    {
        entries.erase(it);
        revision++;
        return;
    }

    it->second.subtract(entry);
    if (!it->second.hasSubObjects())
    {
        entries.erase(it);
    }
    revision++;
}

void Selection::apply(const SelectionEntry& entry, SelectionMode mode)
{
    if (mode == SelectionMode::Remove)
    {
        removeSelection(entry);
    }
    else if (mode == SelectionMode::Add)
    {
        addSelection(entry);
    }
    else
    {
        select(entry);
    }
}

void Selection::apply(const std::vector<SelectionEntry>& newEntries, SelectionMode mode)
{
    if (mode == SelectionMode::Replace)
    {
        clear();
        for (const SelectionEntry& entry : newEntries)
        {
            addSelection(entry);
        }
    }
    else if (mode == SelectionMode::Add)
    {
        for (const SelectionEntry& entry : newEntries)
        {
            addSelection(entry);
        }
    }
    else
    {
        for (const SelectionEntry& entry : newEntries)
        {
            removeSelection(entry);
        }
    }
}

void Selection::deselect(const CADacomb::GUID& targetGuid)
{
    bool erased = false;
    for (auto it = entries.begin(); it != entries.end();)
    {
        if (it->first.second == targetGuid)
        {
            it     = entries.erase(it);
            erased = true;
        }
        else
        {
            it++;
        }
    }
    if (erased)
    {
        revision++;
    }
}

void Selection::deselect(const CADacomb::GUID& targetGuid, const CADacomb::GUID& contextRegionGuid)
{
    if (entries.erase(std::make_pair(contextRegionGuid, targetGuid)) > 0)
    {
        revision++;
    }
}

void Selection::clear()
{
    if (!entries.empty())
    {
        entries.clear();
        revision++;
    }
}

bool Selection::isSelected(const CADacomb::GUID& targetGuid) const
{
    for (const auto& pair : entries)
    {
        if (pair.first.second == targetGuid)
        {
            return true;
        }
    }
    return false;
}

bool Selection::isSelected(const CADacomb::GUID& targetGuid, const CADacomb::GUID& contextRegionGuid) const
{
    return entries.find(std::make_pair(contextRegionGuid, targetGuid)) != entries.end();
}

const SelectionEntry* Selection::findEntry(const CADacomb::GUID& targetGuid) const
{
    auto exactIt = entries.find(std::make_pair(CADacomb::GUID(), targetGuid));
    if (exactIt != entries.end())
    {
        return &exactIt->second;
    }

    for (const auto& pair : entries)
    {
        if (pair.first.second == targetGuid)
        {
            return &pair.second;
        }
    }
    return nullptr;
}

const SelectionEntry* Selection::findEntry(const CADacomb::GUID& targetGuid, const CADacomb::GUID& contextRegionGuid) const
{
    auto it = entries.find(std::make_pair(contextRegionGuid, targetGuid));
    if (it == entries.end())
    {
        return nullptr;
    }
    return &it->second;
}

std::vector<SelectionEntry> Selection::getEntries() const
{
    std::vector<SelectionEntry> result;
    result.reserve(entries.size());
    for (const auto& pair : entries)
    {
        result.push_back(pair.second);
    }
    return result;
}

size_t Selection::getRevision() const
{
    return revision;
}

nlohmann::json Selection::toJson() const
{
    nlohmann::json entriesJson = nlohmann::json::array();
    for (const auto& pair : entries)
    {
        entriesJson.push_back(pair.second.toJson());
    }

    nlohmann::json jsonObject;
    jsonObject["Version"] = 1;
    jsonObject["entries"] = entriesJson;
    return jsonObject;
}

Polyglot::Node Selection::toAPI() const
{
    std::map<std::string, Polyglot::Node> api;
    api["isSelected"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node& input) -> Polyglot::Node { return Polyglot::Node(isSelected(CADacomb::GUID(input["assetGuid"].asString()))); });
    api["getEntries"]  = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(toJson().at("entries")); });
    api["getRevision"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(revision)); });
    api["inspect"]     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(toJson()); });
    return Polyglot::Node(api);
}

void Selection::fromJson(const nlohmann::json& jsonObject)
{
    entries.clear();
    assert(jsonObject.at("Version").get<int>() == 1);
    for (const auto& item : jsonObject.at("entries"))
    {
        SelectionEntry entry;
        entry.fromJson(item);
        std::pair<CADacomb::GUID, CADacomb::GUID> key(entry.getContextRegionGuid(), entry.getTargetGuid());
        entries.emplace(key, std::move(entry));
    }
    revision++;
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Geometry/Voxel/VoxelSubObjectSelection.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Selection/SelectAddDeselectAndJson")
{
    Selection      selection;
    CADacomb::GUID guidA = CADacomb::GUID::random();
    CADacomb::GUID guidB = CADacomb::GUID::random();

    CHECK(selection.getEntries().empty());

    SelectionEntry entryA;
    entryA.setTargetGuid(guidA);
    selection.select(entryA);
    CHECK(selection.getEntries().size() == 1);
    CHECK(selection.isSelected(guidA));

    auto voxelSub = std::make_shared<VoxelSubObjectSelection>(16);
    voxelSub->setVoxel(glm::ivec3(1, 2, 3), true);
    SelectionEntry entryB;
    entryB.setTargetGuid(guidB);
    entryB.addSubObject(voxelSub);
    selection.addSelection(entryB);
    CHECK(selection.getEntries().size() == 2);
    CHECK(selection.isSelected(guidB));

    nlohmann::json serialized = selection.toJson();

    Selection restored;
    restored.fromJson(serialized);
    CHECK(restored.getEntries().size() == 2);
    CHECK(restored.isSelected(guidA));
    CHECK(restored.isSelected(guidB));

    bool foundVoxelSub = false;
    for (const auto& entry : restored.getEntries())
    {
        if (entry.getTargetGuid() == guidB)
        {
            REQUIRE(entry.getSubObjects().size() == 1);
            CHECK(entry.getSubObjects()[0]->getType() == "Voxel");
            foundVoxelSub = true;
        }
    }
    CHECK(foundVoxelSub);

    restored.deselect(guidA);
    CHECK(restored.getEntries().size() == 1);
    CHECK(!restored.isSelected(guidA));

    restored.clear();
    CHECK(restored.getEntries().empty());
}

TEST_CASE("Selection/MergeAndRemoveSubObjects")
{
    Selection      selection;
    CADacomb::GUID guid = CADacomb::GUID::random();

    auto tri1 = std::make_shared<TriangleSubObjectSelection>();
    tri1->add(1);
    SelectionEntry entry1;
    entry1.setTargetGuid(guid);
    entry1.addSubObject(tri1);
    selection.select(entry1);

    auto tri2 = std::make_shared<TriangleSubObjectSelection>();
    tri2->add(2);
    tri2->add(3);
    SelectionEntry entry2;
    entry2.setTargetGuid(guid);
    entry2.addSubObject(tri2);
    selection.addSelection(entry2);

    REQUIRE(selection.getEntries().size() == 1);
    REQUIRE(selection.getEntries()[0].getSubObjects().size() == 1);
    auto mergedTri = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(selection.getEntries()[0].getSubObjects()[0]);
    REQUIRE(mergedTri != nullptr);
    CHECK(mergedTri->getIndices() == std::set<size_t>{ 1, 2, 3 });

    auto triRemove = std::make_shared<TriangleSubObjectSelection>();
    triRemove->add(2);
    SelectionEntry removeEntry;
    removeEntry.setTargetGuid(guid);
    removeEntry.addSubObject(triRemove);
    selection.removeSelection(removeEntry);

    REQUIRE(selection.isSelected(guid));
    auto afterRemove = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(selection.getEntries()[0].getSubObjects()[0]);
    REQUIRE(afterRemove != nullptr);
    CHECK(afterRemove->getIndices() == std::set<size_t>{ 1, 3 });

    auto triRemoveAll = std::make_shared<TriangleSubObjectSelection>();
    triRemoveAll->add(1);
    triRemoveAll->add(3);
    SelectionEntry removeAllEntry;
    removeAllEntry.setTargetGuid(guid);
    removeAllEntry.addSubObject(triRemoveAll);
    selection.removeSelection(removeAllEntry);

    CHECK(!selection.isSelected(guid));
    CHECK(selection.getEntries().empty());
    CHECK(selection.findEntry(guid) == nullptr);
    CHECK(selection.getRevision() >= 4);
}

TEST_CASE("Selection/ApplyReplaceAddRemoveModes")
{
    Selection      selection;
    CADacomb::GUID guidA = CADacomb::GUID::random();
    CADacomb::GUID guidB = CADacomb::GUID::random();

    SelectionEntry entryA;
    entryA.setTargetGuid(guidA);
    SelectionEntry entryB;
    entryB.setTargetGuid(guidB);

    selection.apply(entryA, SelectionMode::Replace);
    CHECK(selection.isSelected(guidA));
    CHECK_FALSE(selection.isSelected(guidB));

    selection.apply(entryB, SelectionMode::Add);
    CHECK(selection.isSelected(guidA));
    CHECK(selection.isSelected(guidB));

    selection.apply(entryA, SelectionMode::Remove);
    CHECK_FALSE(selection.isSelected(guidA));
    CHECK(selection.isSelected(guidB));
}

TEST_CASE("Selection/MultipleInstancesByContextRegion")
{
    Selection      selection;
    CADacomb::GUID contentGuid = CADacomb::GUID::random();
    CADacomb::GUID regionA     = CADacomb::GUID::random();
    CADacomb::GUID regionB     = CADacomb::GUID::random();

    SelectionEntry entryA;
    entryA.setTargetGuid(contentGuid);
    entryA.setContextRegionGuid(regionA);

    SelectionEntry entryB;
    entryB.setTargetGuid(contentGuid);
    entryB.setContextRegionGuid(regionB);

    selection.addSelection(entryA);
    selection.addSelection(entryB);

    REQUIRE(selection.getEntries().size() == 2);
    CHECK(selection.isSelected(contentGuid));
    CHECK(selection.isSelected(contentGuid, regionA));
    CHECK(selection.isSelected(contentGuid, regionB));
    CHECK(selection.findEntry(contentGuid, regionA) != nullptr);
    CHECK(selection.findEntry(contentGuid, regionB) != nullptr);

    nlohmann::json serialized = selection.toJson();
    Selection      restored;
    restored.fromJson(serialized);
    REQUIRE(restored.getEntries().size() == 2);
    CHECK(restored.isSelected(contentGuid, regionA));
    CHECK(restored.isSelected(contentGuid, regionB));

    restored.deselect(contentGuid, regionA);
    CHECK_FALSE(restored.isSelected(contentGuid, regionA));
    CHECK(restored.isSelected(contentGuid, regionB));
    CHECK(restored.isSelected(contentGuid));

    restored.deselect(contentGuid);
    CHECK_FALSE(restored.isSelected(contentGuid));
    CHECK(restored.getEntries().empty());
}
#endif
