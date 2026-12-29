#include "Geometry/Triangulation/TriangulationAsset.h"
#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include <cassert>
#include <functional>
#include <map>

#include "Animation/Skinning/SkinningTargetPort.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Geometry/Triangulation/Attributes/FaceValuesTargetPort.h"
#include "Geometry/Triangulation/Attributes/UVTargetPort.h"
#include "Physics/CollisionShape/CollisionShapeTargetPort.h"
#include "Physics/SoftBody/SoftBodyTargetPort.h"
#include "Resources/Material/MaterialTargetPort.h"
#include "Resources/Texture/TextureTargetPort.h"
#include <cassert>

#include <cassert>
#include <sstream>
#include <stdexcept>

TriangulationAsset::TriangulationAsset()
  : triangulation(std::make_unique<CADacomb::Triangulation>())
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<MaterialTargetPort>());
    addPort(std::make_unique<TextureTargetPort>());
    addPort(std::make_unique<UVTargetPort>());
    addPort(std::make_unique<FaceValuesTargetPort>());
    addPort(std::make_unique<SoftBodyTargetPort>());
    addPort(std::make_unique<CollisionShapeTargetPort>());
    addPort(std::make_unique<SkinningTargetPort>());
    syncPortMetrics();
}

TriangulationAsset::~TriangulationAsset() {}

std::string TriangulationAsset::getType() const
{
    return "Triangulation";
}

std::string TriangulationAsset::getDescription() const
{
    return "Asset: Triangulation\nPurpose: Triangle mesh with visual properties. Stores triangulated surface geometry (vertices, indices) and its visual properties such as color.";
}

void TriangulationAsset::syncPortMetrics()
{
    size_t faceCount   = 0;
    size_t vertexCount = 0;
    if (triangulation)
    {
        faceCount   = triangulation->indices.empty() ? (triangulation->vertices.size() / 3) : (triangulation->indices.size() / 3);
        vertexCount = triangulation->vertices.size();
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : getPorts())
    {
        if (auto uvPort = std::dynamic_pointer_cast<UVTargetPort>(port))
        {
            uvPort->setCornerCount(faceCount * 3);
        }
        else if (auto fvPort = std::dynamic_pointer_cast<FaceValuesTargetPort>(port))
        {
            fvPort->setFaceCount(faceCount);
        }
        else if (auto skinPort = std::dynamic_pointer_cast<SkinningTargetPort>(port))
        {
            skinPort->setVertexCount(vertexCount);
        }
    }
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
    syncPortMetrics();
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

Polyglot::Node TriangulationAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getVertexCount"]   = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node
                                                                                   { return Polyglot::Node(static_cast<int64_t>(triangulation ? triangulation->vertices.size() : 0u)); });
    api["getTriangleCount"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          const size_t tCount = triangulation ? (triangulation->indices.empty() ? (triangulation->vertices.size() / 3u) : (triangulation->indices.size() / 3u)) : 0u;
          return Polyglot::Node(static_cast<int64_t>(tCount));
      });
    api["getAABB"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          if (!triangulation)
          {
              return Polyglot::Node();
          }
          const std::pair<glm::dvec3, glm::dvec3> bounds = triangulation->getAABB();
          std::map<std::string, Polyglot::Node>   result;
          result["min"] = Polyglot::Node(nlohmann::json::array({ bounds.first.x, bounds.first.y, bounds.first.z }));
          result["max"] = Polyglot::Node(nlohmann::json::array({ bounds.second.x, bounds.second.y, bounds.second.z }));
          return Polyglot::Node(result);
      });
    return Polyglot::Node(api);
}

nlohmann::json TriangulationAsset::toJson(CADacomb::ResourceStore& resourceStore) const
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
        {     "Version",           1 },
        { "ResourceKey", resourceKey }
    };
    return json;
}

void TriangulationAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    std::string          resourceKey = assetData.at("ResourceKey").get<std::string>();
    std::vector<uint8_t> bytes       = resourceStore.read(resourceKey);
    std::istringstream   stream(std::string(bytes.begin(), bytes.end()), std::ios::binary);
    triangulation = CADacomb::Triangulation::fromSTLStream(stream);
    syncPortMetrics();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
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

    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(2.0, 0.0, 0.0), glm::dvec3(0.0, 3.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    original.setTriangulation(std::move(tri));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".stl"));

    TriangulationAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "BracketMesh");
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
