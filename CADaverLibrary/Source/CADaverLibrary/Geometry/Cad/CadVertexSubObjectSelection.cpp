#include "Geometry/Cad/CadVertexSubObjectSelection.h"
#include <cassert>

CadVertexSubObjectSelection::CadVertexSubObjectSelection() {}

CadVertexSubObjectSelection::~CadVertexSubObjectSelection() {}

std::string CadVertexSubObjectSelection::getType() const
{
    return "CadVertex";
}

std::shared_ptr<SubObjectSelection> CadVertexSubObjectSelection::clone() const
{
    auto copy       = std::make_shared<CadVertexSubObjectSelection>();
    copy->vertexIds = vertexIds;
    return copy;
}

bool CadVertexSubObjectSelection::isEmpty() const
{
    return vertexIds.empty();
}

void CadVertexSubObjectSelection::merge(const SubObjectSelection& other)
{
    const auto* otherVertex = dynamic_cast<const CadVertexSubObjectSelection*>(&other);
    if (!otherVertex)
    {
        return;
    }

    for (long id : otherVertex->vertexIds)
    {
        vertexIds.insert(id);
    }
}

void CadVertexSubObjectSelection::subtract(const SubObjectSelection& other)
{
    const auto* otherVertex = dynamic_cast<const CadVertexSubObjectSelection*>(&other);
    if (!otherVertex)
    {
        return;
    }

    for (long id : otherVertex->vertexIds)
    {
        vertexIds.erase(id);
    }
}

nlohmann::json CadVertexSubObjectSelection::toJson() const
{
    nlohmann::json idsJson = nlohmann::json::array();
    for (long id : vertexIds)
    {
        idsJson.push_back(id);
    }

    nlohmann::json jsonObject;
    jsonObject["Version"]   = 1;
    jsonObject["type"]      = getType();
    jsonObject["vertexIds"] = idsJson;
    return jsonObject;
}

void CadVertexSubObjectSelection::fromJson(const nlohmann::json& jsonObject)
{
    vertexIds.clear();
    assert(jsonObject.at("Version").get<int>() == 1);
    for (const auto& item : jsonObject.at("vertexIds"))
    {
        vertexIds.insert(item.get<long>());
    }
}

void CadVertexSubObjectSelection::add(long id)
{
    vertexIds.insert(id);
}

void CadVertexSubObjectSelection::remove(long id)
{
    vertexIds.erase(id);
}

void CadVertexSubObjectSelection::clear()
{
    vertexIds.clear();
}

bool CadVertexSubObjectSelection::contains(long id) const
{
    return vertexIds.find(id) != vertexIds.end();
}

std::set<long> CadVertexSubObjectSelection::getIds() const
{
    return std::set<long>(vertexIds.begin(), vertexIds.end());
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadVertexSubObjectSelection/JsonMergeSubtractRoundTrip")
{
    CadVertexSubObjectSelection original;
    CHECK(original.isEmpty());
    original.add(19);
    original.add(22);
    original.add(19);

    CHECK(original.getType() == "CadVertex");
    CHECK_FALSE(original.isEmpty());
    CHECK(original.getIds() == std::set<long>{ 19, 22 });

    nlohmann::json              serialized = original.toJson();
    CadVertexSubObjectSelection restored;
    restored.fromJson(serialized);
    CHECK(restored.getIds() == std::set<long>{ 19, 22 });

    CadVertexSubObjectSelection extra;
    extra.add(22);
    extra.add(25);
    restored.merge(extra);
    CHECK(restored.getIds() == std::set<long>{ 19, 22, 25 });

    restored.subtract(original);
    CHECK(restored.getIds() == std::set<long>{ 25 });

    restored.clear();
    CHECK(restored.isEmpty());
}
#endif
