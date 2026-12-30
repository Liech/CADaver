#include "Workspace/Selection/SelectionEntry.h"
#include <cassert>

#include "Workspace/Selection/SubObjectSelection.h"
#include "Workspace/Selection/SubObjectSelectionFactory.h"

#include <string>
#include <utility>

SelectionEntry::SelectionEntry() {}

SelectionEntry::~SelectionEntry() {}

const CADacomb::GUID& SelectionEntry::getTargetGuid() const
{
    return targetGuid;
}

void SelectionEntry::setTargetGuid(const CADacomb::GUID& guid)
{
    targetGuid = guid;
}

const CADacomb::GUID& SelectionEntry::getContextRegionGuid() const
{
    return contextRegionGuid;
}

void SelectionEntry::setContextRegionGuid(const CADacomb::GUID& guid)
{
    contextRegionGuid = guid;
}

bool SelectionEntry::hasContextRegion() const
{
    return !contextRegionGuid.isEmpty();
}

std::vector<std::shared_ptr<const SubObjectSelection>> SelectionEntry::getSubObjects() const
{
    std::vector<std::shared_ptr<const SubObjectSelection>> result;
    result.reserve(subObjects.size());
    for (const auto& subObject : subObjects)
    {
        result.push_back(subObject);
    }
    return result;
}

bool SelectionEntry::hasSubObjects() const
{
    return !subObjects.empty();
}

void SelectionEntry::addSubObject(std::shared_ptr<SubObjectSelection> subObject)
{
    if (!subObject || subObject->isEmpty())
    {
        return;
    }

    for (auto& existing : subObjects)
    {
        if (existing && existing->getType() == subObject->getType())
        {
            existing->merge(*subObject);
            return;
        }
    }

    subObjects.push_back(std::move(subObject));
}

void SelectionEntry::removeSubObject(const std::string& type)
{
    for (auto it = subObjects.begin(); it != subObjects.end();)
    {
        if (*it && (*it)->getType() == type)
        {
            it = subObjects.erase(it);
        }
        else
        {
            it++;
        }
    }
}

void SelectionEntry::clearSubObjects()
{
    subObjects.clear();
}

void SelectionEntry::merge(const SelectionEntry& other)
{
    for (const auto& otherSub : other.subObjects)
    {
        if (!otherSub || otherSub->isEmpty())
        {
            continue;
        }

        bool merged = false;
        for (auto& existing : subObjects)
        {
            if (existing && existing->getType() == otherSub->getType())
            {
                existing->merge(*otherSub);
                merged = true;
                break;
            }
        }

        if (!merged)
        {
            subObjects.push_back(otherSub->clone());
        }
    }
}

void SelectionEntry::subtract(const SelectionEntry& other)
{
    for (const auto& otherSub : other.subObjects)
    {
        if (!otherSub)
        {
            continue;
        }

        for (auto it = subObjects.begin(); it != subObjects.end();)
        {
            if (*it && (*it)->getType() == otherSub->getType())
            {
                (*it)->subtract(*otherSub);
                if ((*it)->isEmpty())
                {
                    it = subObjects.erase(it);
                    continue;
                }
            }
            it++;
        }
    }
}

nlohmann::json SelectionEntry::toJson() const
{
    nlohmann::json subObjectsJson = nlohmann::json::array();
    for (const auto& subObject : subObjects)
    {
        if (subObject)
        {
            subObjectsJson.push_back(subObject->toJson());
        }
    }

    nlohmann::json jsonObject;
    jsonObject["Version"]           = 1;
    jsonObject["targetGuid"]        = targetGuid.toString();
    jsonObject["contextRegionGuid"] = contextRegionGuid.toString();
    jsonObject["subObjects"]        = subObjectsJson;
    return jsonObject;
}

void SelectionEntry::fromJson(const nlohmann::json& jsonObject)
{
    assert(jsonObject.at("Version").get<int>() == 1);
    subObjects.clear();
    targetGuid        = CADacomb::GUID(jsonObject.at("targetGuid").get<std::string>());
    contextRegionGuid = CADacomb::GUID(jsonObject.at("contextRegionGuid").get<std::string>());
    for (const auto& item : jsonObject.at("subObjects"))
    {
        subObjects.push_back(SubObjectSelectionFactory::fromJson(item));
    }
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Geometry/Voxel/VoxelSubObjectSelection.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("SelectionEntry/JsonRoundTripAndMultipleSubObjects")
{
    CADacomb::GUID guid       = CADacomb::GUID::random();
    CADacomb::GUID regionGuid = CADacomb::GUID::random();
    SelectionEntry entry;
    entry.setTargetGuid(guid);
    entry.setContextRegionGuid(regionGuid);

    auto triSub = std::make_shared<TriangleSubObjectSelection>();
    triSub->add(5);
    entry.addSubObject(triSub);

    auto voxelSub = std::make_shared<VoxelSubObjectSelection>(16);
    voxelSub->setVoxel(glm::ivec3(1, 2, 3), true);
    voxelSub->setVoxel(glm::ivec3(4, 5, 6), true);
    entry.addSubObject(voxelSub);

    nlohmann::json serialized = entry.toJson();

    SelectionEntry restored;
    restored.fromJson(serialized);
    CHECK(restored.getTargetGuid() == guid);
    CHECK(restored.getContextRegionGuid() == regionGuid);
    CHECK(restored.hasContextRegion());
    REQUIRE(restored.getSubObjects().size() == 2);
    CHECK(restored.getSubObjects()[0]->getType() == "Triangle");
    CHECK(restored.getSubObjects()[1]->getType() == "Voxel");

    restored.removeSubObject("Triangle");
    REQUIRE(restored.getSubObjects().size() == 1);
    CHECK(restored.getSubObjects()[0]->getType() == "Voxel");

    restored.clearSubObjects();
    CHECK(restored.getSubObjects().empty());
}
#endif
