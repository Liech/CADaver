#include "Database/Asset/Geometry/TriangulationAsset.h"

#include "Database/Port/Target/FaceValuesTargetPort.h"
#include "Database/Port/Target/PhysicsTargetPort.h"
#include "Database/Port/Target/SkinningTargetPort.h"
#include "Database/Port/Target/TextureTargetPort.h"
#include "Database/Port/Target/UVTargetPort.h"

#include <sstream>
#include <stdexcept>

TriangulationAsset::TriangulationAsset()
  : triangulation(std::make_unique<CADacomb::Triangulation>())
{
}

TriangulationAsset::~TriangulationAsset() {}

std::string TriangulationAsset::getType() const
{
    return "Triangulation";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> TriangulationAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = Asset::createPorts();
    ports.push_back(std::make_unique<TextureTargetPort>());
    ports.push_back(std::make_unique<UVTargetPort>());
    ports.push_back(std::make_unique<FaceValuesTargetPort>());
    ports.push_back(std::make_unique<PhysicsTargetPort>());
    ports.push_back(std::make_unique<SkinningTargetPort>());
    return ports;
}

const CADacomb::Triangulation& TriangulationAsset::getTriangulation() const
{
    return *triangulation;
}

CADacomb::Triangulation& TriangulationAsset::getTriangulation()
{
    return *triangulation;
}

void TriangulationAsset::setTriangulation(std::unique_ptr<CADacomb::Triangulation> tri)
{
    triangulation = std::move(tri);
    markModified();
}

const glm::vec3& TriangulationAsset::getMeshColor() const
{
    return meshColor;
}

void TriangulationAsset::setMeshColor(const glm::vec3& color)
{
    meshColor = color;
    markModified();
}

size_t TriangulationAsset::getSizeInBytes() const
{
    size_t size = sizeof(TriangulationAsset);
    size += getName().capacity();

    if (triangulation)
    {
        size += sizeof(CADacomb::Triangulation);
        size += triangulation->vertices.capacity() * sizeof(glm::dvec3);
        size += triangulation->indices.capacity() * sizeof(size_t);
    }

    return size;
}

nlohmann::json TriangulationAsset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (triangulation && !triangulation->indices.empty())
    {
        std::ostringstream stream(std::ios::binary);
        triangulation->saveAsSTL(stream);
        std::string          stlStr = stream.str();
        std::vector<uint8_t> bytes(stlStr.begin(), stlStr.end());
        resourceKey = resourceStore.write(getId().toString() + ".stl", bytes);
    }

    json["AssetData"] = {
        {     "Version",                                         1 },
        { "ResourceKey",                               resourceKey },
        {   "MeshColor", { meshColor.x, meshColor.y, meshColor.z } }
    };
    return json;
}

void TriangulationAsset::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported TriangulationAsset version");
    }

    const nlohmann::json& colorJson = assetData.at("MeshColor");
    meshColor                       = glm::vec3(colorJson.at(0).get<float>(), colorJson.at(1).get<float>(), colorJson.at(2).get<float>());

    std::string resourceKey = assetData.at("ResourceKey").get<std::string>();
    if (!resourceKey.empty())
    {
        std::vector<uint8_t>                     bytes = resourceStore.read(resourceKey);
        std::istringstream                       stream(std::string(bytes.begin(), bytes.end()), std::ios::binary);
        std::unique_ptr<CADacomb::Triangulation> loaded = CADacomb::Triangulation::fromSTLStream(stream);
        if (!loaded)
        {
            throw std::runtime_error("Failed to decode STL resource: " + resourceKey);
        }
        triangulation = std::move(loaded);
    }
    else
    {
        triangulation = std::make_unique<CADacomb::Triangulation>();
    }

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TriangulationAsset/getSizeInBytes")
{
    TriangulationAsset asset;
    asset.setName("TestAsset");
    CHECK(asset.getType() == "Triangulation");
    REQUIRE(asset.getSizeInBytes() >= sizeof(TriangulationAsset));

    auto tri = std::make_unique<CADacomb::Triangulation>();
    tri->vertices.push_back(glm::dvec3(0.0));
    tri->indices.push_back(0);
    asset.setTriangulation(std::move(tri));
    REQUIRE(asset.getSizeInBytes() > sizeof(TriangulationAsset));
}

TEST_CASE("TriangulationAsset/JsonRoundTripWithResourceStore")
{
    TriangulationAsset original;
    original.setName("BracketMesh");
    original.setMeshColor(glm::vec3(0.1f, 0.2f, 0.3f));

    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(2.0, 0.0, 0.0), glm::dvec3(0.0, 3.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    original.setTriangulation(std::move(tri));

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".stl"));

    TriangulationAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "BracketMesh");
    CHECK(restored.getMeshColor().x == Catch::Approx(0.1f));
    CHECK(restored.getMeshColor().y == Catch::Approx(0.2f));
    CHECK(restored.getMeshColor().z == Catch::Approx(0.3f));
    REQUIRE(restored.getTriangulation().vertices.size() == 3);
    REQUIRE(restored.getTriangulation().indices.size() == 3);
    std::pair<glm::dvec3, glm::dvec3> aabb = restored.getTriangulation().getAABB();
    CHECK(aabb.first.x == Catch::Approx(0.0));
    CHECK(aabb.first.y == Catch::Approx(0.0));
    CHECK(aabb.first.z == Catch::Approx(0.0));
    CHECK(aabb.second.x == Catch::Approx(2.0));
    CHECK(aabb.second.y == Catch::Approx(3.0));
    CHECK(aabb.second.z == Catch::Approx(0.0));
}
#endif
