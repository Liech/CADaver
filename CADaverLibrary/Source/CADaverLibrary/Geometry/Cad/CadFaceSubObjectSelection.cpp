#include "Geometry/Cad/CadFaceSubObjectSelection.h"
#include <cassert>

CadFaceSubObjectSelection::CadFaceSubObjectSelection() {}

CadFaceSubObjectSelection::~CadFaceSubObjectSelection() {}

std::string CadFaceSubObjectSelection::getType() const
{
    return "CadFace";
}

std::shared_ptr<SubObjectSelection> CadFaceSubObjectSelection::clone() const
{
    auto copy     = std::make_shared<CadFaceSubObjectSelection>();
    copy->faceIds = faceIds;
    return copy;
}

bool CadFaceSubObjectSelection::isEmpty() const
{
    return faceIds.empty();
}

void CadFaceSubObjectSelection::merge(const SubObjectSelection& other)
{
    const auto* otherFace = dynamic_cast<const CadFaceSubObjectSelection*>(&other);
    if (!otherFace)
    {
        return;
    }

    for (long id : otherFace->faceIds)
    {
        faceIds.insert(id);
    }
}

void CadFaceSubObjectSelection::subtract(const SubObjectSelection& other)
{
    const auto* otherFace = dynamic_cast<const CadFaceSubObjectSelection*>(&other);
    if (!otherFace)
    {
        return;
    }

    for (long id : otherFace->faceIds)
    {
        faceIds.erase(id);
    }
}

nlohmann::json CadFaceSubObjectSelection::toJson() const
{
    nlohmann::json idsJson = nlohmann::json::array();
    for (long id : faceIds)
    {
        idsJson.push_back(id);
    }

    nlohmann::json jsonObject;
    jsonObject["Version"] = 2;
    jsonObject["type"]    = getType();
    jsonObject["faceIds"] = idsJson;
    return jsonObject;
}

void CadFaceSubObjectSelection::fromJson(const nlohmann::json& jsonObject)
{
    faceIds.clear();
    assert(jsonObject.at("Version").get<int>() == 2);
    for (const auto& item : jsonObject.at("faceIds"))
    {
        faceIds.insert(item.get<long>());
    }
}

void CadFaceSubObjectSelection::add(long id)
{
    faceIds.insert(id);
}

void CadFaceSubObjectSelection::remove(long id)
{
    faceIds.erase(id);
}

void CadFaceSubObjectSelection::clear()
{
    faceIds.clear();
}

bool CadFaceSubObjectSelection::contains(long id) const
{
    return faceIds.find(id) != faceIds.end();
}

std::set<long> CadFaceSubObjectSelection::getIds() const
{
    return std::set<long>(faceIds.begin(), faceIds.end());
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadFaceSubObjectSelection/JsonMergeSubtractRoundTrip")
{
    CadFaceSubObjectSelection original;
    CHECK(original.isEmpty());
    original.add(1);
    original.add(4);
    original.add(1);

    CHECK(original.getType() == "CadFace");
    CHECK_FALSE(original.isEmpty());
    CHECK(original.getIds() == std::set<long>{ 1, 4 });

    nlohmann::json            serialized = original.toJson();
    CadFaceSubObjectSelection restored;
    restored.fromJson(serialized);
    CHECK(restored.getIds() == std::set<long>{ 1, 4 });

    CadFaceSubObjectSelection extra;
    extra.add(4);
    extra.add(7);
    restored.merge(extra);
    CHECK(restored.getIds() == std::set<long>{ 1, 4, 7 });

    restored.subtract(original);
    CHECK(restored.getIds() == std::set<long>{ 7 });

    restored.clear();
    CHECK(restored.isEmpty());
}
#endif