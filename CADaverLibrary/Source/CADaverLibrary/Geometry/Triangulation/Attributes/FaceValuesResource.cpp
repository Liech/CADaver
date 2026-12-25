#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include <cassert>
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"

#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Triangulation/Attributes/FaceValuesSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

FaceValuesResource::FaceValuesResource()
  : metadata(nlohmann::json::object())
  , luaScript(getDefaultLuaScript())
{
}

FaceValuesResource::~FaceValuesResource() {}

std::string FaceValuesResource::getType() const
{
    return "FaceValuesResource";
}

std::string FaceValuesResource::getDescription() const
{
    return "Asset: FaceValuesResource\nPurpose: Per-face values with color mapping. Assigns indexed JSON values to the faces of a triangulation and maps them to colors using a Lua color mapping script.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> FaceValuesResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<FaceValuesSourcePort>());
    return ports;
}

bool FaceValuesResource::canConnect(const CADacomb::SceneGraph::PortConnection&, const CADacomb::Scene::Asset& otherAsset) const
{
    const auto* triAsset = dynamic_cast<const TriangulationAsset*>(&otherAsset);
    if (!triAsset)
    {
        return false;
    }

    const CADacomb::Triangulation& tri       = triAsset->getTriangulation();
    size_t                         faceCount = tri.indices.empty() ? (tri.vertices.size() / 3) : (tri.indices.size() / 3);
    return faceValueIndices.size() == faceCount;
}

size_t FaceValuesResource::getSizeInBytes() const
{
    size_t total = sizeof(FaceValuesResource) + luaScript.capacity();
    total += faceValueIndices.capacity() * sizeof(uint32_t);
    total += values.capacity() * sizeof(nlohmann::json);
    for (const nlohmann::json& entry : values)
    {
        total += entry.dump().size();
    }
    total += metadata.dump().size();
    return total;
}

const std::vector<nlohmann::json>& FaceValuesResource::getValues() const
{
    return values;
}

void FaceValuesResource::setValues(const std::vector<nlohmann::json>& newValues)
{
    values = newValues;
    markModified();
}

const std::vector<uint32_t>& FaceValuesResource::getFaceValueIndices() const
{
    return faceValueIndices;
}

void FaceValuesResource::setFaceValueIndices(const std::vector<uint32_t>& newFaceValueIndices)
{
    faceValueIndices = newFaceValueIndices;
    markModified();
}

const nlohmann::json& FaceValuesResource::getMetadata() const
{
    return metadata;
}

void FaceValuesResource::setMetadata(const nlohmann::json& newMetadata)
{
    metadata = newMetadata;
    markModified();
}

const std::string& FaceValuesResource::getLuaScript() const
{
    return luaScript;
}

void FaceValuesResource::setLuaScript(const std::string& newLuaScript)
{
    luaScript = newLuaScript;
    markModified();
}

std::string FaceValuesResource::getDefaultLuaScript()
{
    return "function getColor(entry, meta)\n"
           "    local palette = {\n"
           "        { 0.90, 0.25, 0.25 },\n"
           "        { 0.25, 0.75, 0.35 },\n"
           "        { 0.25, 0.50, 0.90 },\n"
           "        { 0.95, 0.75, 0.20 },\n"
           "        { 0.70, 0.35, 0.85 },\n"
           "        { 0.20, 0.80, 0.80 },\n"
           "        { 0.95, 0.50, 0.20 },\n"
           "        { 0.60, 0.60, 0.60 }\n"
           "    }\n"
           "    local id = 0\n"
           "    if type(entry) == \"number\" then\n"
           "        id = math.floor(entry)\n"
           "    elseif type(entry) == \"table\" then\n"
           "        if type(entry.cluster) == \"number\" then\n"
           "            id = math.floor(entry.cluster)\n"
           "        elseif type(entry.id) == \"number\" then\n"
           "            id = math.floor(entry.id)\n"
           "        elseif type(entry.label) == \"number\" then\n"
           "            id = math.floor(entry.label)\n"
           "        elseif type(entry.r) == \"number\" and type(entry.g) == \"number\" and type(entry.b) == \"number\" then\n"
           "            return { entry.r, entry.g, entry.b }\n"
           "        end\n"
           "    end\n"
           "    local idx = (math.abs(id) % #palette) + 1\n"
           "    return palette[idx]\n"
           "end\n";
}

nlohmann::json FaceValuesResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {          "Version",                1 },
        {           "values",           values },
        { "faceValueIndices", faceValueIndices },
        {         "metadata",         metadata },
        {        "luaScript",        luaScript }
    };
    return json;
}

void FaceValuesResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    values           = assetData.at("values").get<std::vector<nlohmann::json>>();
    faceValueIndices = assetData.at("faceValueIndices").get<std::vector<uint32_t>>();
    metadata         = assetData.at("metadata");
    luaScript        = assetData.at("luaScript").get<std::string>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("FaceValuesResource/TopologyCanConnectAndJsonRoundTrip")
{
    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    TriangulationAsset triAsset;
    triAsset.setTriangulation(std::move(tri));

    FaceValuesResource fv;
    fv.setValues({ { { "cluster", 0 } } });
    fv.setFaceValueIndices({ 0 });

    CADacomb::SceneGraph::PortConnection dummyConn;
    CHECK(fv.canConnect(dummyConn, triAsset));

    fv.setFaceValueIndices({ 0, 0 });
    CHECK_FALSE(fv.canConnect(dummyConn, triAsset));
    fv.setFaceValueIndices({ 0 });

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = fv.toJson(store);

    FaceValuesResource restored;
    restored.fromJson(json, store);
    REQUIRE(restored.getValues().size() == 1);
    CHECK(restored.getValues()[0].at("cluster").get<int>() == 0);
    CHECK(restored.getFaceValueIndices() == std::vector<uint32_t>{ 0 });
}
#endif
