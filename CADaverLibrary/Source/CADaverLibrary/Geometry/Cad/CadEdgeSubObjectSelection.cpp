#include "Geometry/Cad/CadEdgeSubObjectSelection.h"
#include <cassert>

CadEdgeSubObjectSelection::CadEdgeSubObjectSelection() {}

CadEdgeSubObjectSelection::~CadEdgeSubObjectSelection() {}

std::string CadEdgeSubObjectSelection::getType() const
{
    return "CadEdge";
}

std::shared_ptr<SubObjectSelection> CadEdgeSubObjectSelection::clone() const
{
    auto copy     = std::make_shared<CadEdgeSubObjectSelection>();
    copy->edgeIds = edgeIds;
    return copy;
}

bool CadEdgeSubObjectSelection::isEmpty() const
{
    return edgeIds.empty();
}

void CadEdgeSubObjectSelection::merge(const SubObjectSelection& other)
{
    const auto* otherEdge = dynamic_cast<const CadEdgeSubObjectSelection*>(&other);
    if (!otherEdge)
    {
        return;
    }

    for (long id : otherEdge->edgeIds)
    {
        edgeIds.insert(id);
    }
}

void CadEdgeSubObjectSelection::subtract(const SubObjectSelection& other)
{
    const auto* otherEdge = dynamic_cast<const CadEdgeSubObjectSelection*>(&other);
    if (!otherEdge)
    {
        return;
    }

    for (long id : otherEdge->edgeIds)
    {
        edgeIds.erase(id);
    }
}

nlohmann::json CadEdgeSubObjectSelection::toJson() const
{
    nlohmann::json idsJson = nlohmann::json::array();
    for (long id : edgeIds)
    {
        idsJson.push_back(id);
    }

    nlohmann::json jsonObject;
    jsonObject["Version"] = 1;
    jsonObject["type"]    = getType();
    jsonObject["edgeIds"] = idsJson;
    return jsonObject;
}

void CadEdgeSubObjectSelection::fromJson(const nlohmann::json& jsonObject)
{
    edgeIds.clear();
    assert(jsonObject.at("Version").get<int>() == 1);
    for (const auto& item : jsonObject.at("edgeIds"))
    {
        edgeIds.insert(item.get<long>());
    }
}

void CadEdgeSubObjectSelection::add(long id)
{
    edgeIds.insert(id);
}

void CadEdgeSubObjectSelection::remove(long id)
{
    edgeIds.erase(id);
}

void CadEdgeSubObjectSelection::clear()
{
    edgeIds.clear();
}

bool CadEdgeSubObjectSelection::contains(long id) const
{
    return edgeIds.find(id) != edgeIds.end();
}

std::set<long> CadEdgeSubObjectSelection::getIds() const
{
    return std::set<long>(edgeIds.begin(), edgeIds.end());
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadEdgeSubObjectSelection/JsonMergeSubtractRoundTrip")
{
    CadEdgeSubObjectSelection original;
    CHECK(original.isEmpty());
    original.add(7);
    original.add(12);
    original.add(7);

    CHECK(original.getType() == "CadEdge");
    CHECK_FALSE(original.isEmpty());
    CHECK(original.getIds() == std::set<long>{ 7, 12 });

    nlohmann::json            serialized = original.toJson();
    CadEdgeSubObjectSelection restored;
    restored.fromJson(serialized);
    CHECK(restored.getIds() == std::set<long>{ 7, 12 });

    CadEdgeSubObjectSelection extra;
    extra.add(12);
    extra.add(15);
    restored.merge(extra);
    CHECK(restored.getIds() == std::set<long>{ 7, 12, 15 });

    restored.subtract(original);
    CHECK(restored.getIds() == std::set<long>{ 15 });

    restored.clear();
    CHECK(restored.isEmpty());
}
#endif
