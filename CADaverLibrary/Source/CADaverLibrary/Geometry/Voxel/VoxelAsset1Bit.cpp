#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include <cassert>
#include <functional>
#include <map>

#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Physics/CollisionShape/CollisionShapeTargetPort.h"
#include "Resources/Material/MaterialTargetPort.h"
#include <cassert>

#include <cassert>
#include <sstream>
#include <stdexcept>

VoxelAsset1Bit::VoxelAsset1Bit()
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<MaterialTargetPort>());
    addPort(std::make_unique<CollisionShapeTargetPort>());
}

VoxelAsset1Bit::~VoxelAsset1Bit() {}

std::string VoxelAsset1Bit::getType() const
{
    return "Voxel1Bit";
}

std::string VoxelAsset1Bit::getDescription() const
{
    return "Asset: Voxel1Bit\nPurpose: 1-bit binary voxel volume. Sparse voxel octree storing occupied/empty voxels (SVO of bool). Convertible to and from 8-bit voxels and other geometry.";
}

uint32_t VoxelAsset1Bit::getDimension() const
{
    return svo ? svo->getDimension() : 0u;
}

bool VoxelAsset1Bit::hasSVO() const
{
    return svo != nullptr;
}

const CADacomb::SVO<bool>& VoxelAsset1Bit::getSVO() const
{
    return *svo;
}

CADacomb::SVO<bool>& VoxelAsset1Bit::getSVO()
{
    return *svo;
}

void VoxelAsset1Bit::setSVO(std::unique_ptr<CADacomb::SVO<bool>> newSvo)
{
    svo = std::move(newSvo);
    markModified();
}

const CADacomb::AABB3& VoxelAsset1Bit::getAABB() const
{
    return aabb;
}

void VoxelAsset1Bit::setAABB(const CADacomb::AABB3& newAABB)
{
    aabb = newAABB;
    markModified();
}

size_t VoxelAsset1Bit::getSizeInBytes() const
{
    size_t size = sizeof(VoxelAsset1Bit);
    size += getName().capacity();

    if (svo)
    {
        size += sizeof(CADacomb::SVO<bool>);
        size += svo->getRaw().capacity() * sizeof(CADacomb::SVONode<bool>);
        size += svo->getFreeBlocks().capacity() * sizeof(uint32_t);
    }

    return size;
}

Polyglot::Node VoxelAsset1Bit::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getDimension"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(getDimension())); });
    api["hasSVO"]       = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(hasSVO()); });
    api["getAABB"]      = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          std::map<std::string, Polyglot::Node> result;
          result["min"] = Polyglot::Node(nlohmann::json::array({ aabb.getMin().x, aabb.getMin().y, aabb.getMin().z }));
          result["max"] = Polyglot::Node(nlohmann::json::array({ aabb.getMax().x, aabb.getMax().y, aabb.getMax().z }));
          return Polyglot::Node(result);
      });
    return Polyglot::Node(api);
}

nlohmann::json VoxelAsset1Bit::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (svo != nullptr)
    {
        std::ostringstream stream(std::ios::binary);
        CADacomb::SVOFile::save(stream, *svo, aabb);
        std::string          str = stream.str();
        std::vector<uint8_t> bytes(str.begin(), str.end());
        resourceKey = resourceStore.write(getId().toString() + ".cadacombsvo", bytes);
    }

    json["AssetData"] = {
        {     "Version",                                                     1 },
        { "ResourceKey",                                           resourceKey },
        {   "BoundsMin", { aabb.getMin().x, aabb.getMin().y, aabb.getMin().z } },
        {   "BoundsMax", { aabb.getMax().x, aabb.getMax().y, aabb.getMax().z } }
    };
    return json;
}

void VoxelAsset1Bit::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    const nlohmann::json& minJson = assetData.at("BoundsMin");
    const nlohmann::json& maxJson = assetData.at("BoundsMax");
    aabb                          = CADacomb::AABB3(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                                    glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>()));

    std::string                       resourceKey = assetData.at("ResourceKey").get<std::string>();
    std::vector<uint8_t>              bytes       = resourceStore.read(resourceKey);
    std::istringstream                stream(std::string(bytes.begin(), bytes.end()), std::ios::binary);
    CADacomb::AABB3                   svoBounds;
    std::unique_ptr<CADacomb::AnySVO> loaded  = CADacomb::SVOFile::load(stream, svoBounds);
    CADacomb::SVO<bool>&              boolRef = dynamic_cast<CADacomb::SVO<bool>&>(*loaded);
    loaded.release();
    svo = std::unique_ptr<CADacomb::SVO<bool>>(&boolRef);
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxelAsset1Bit/getSizeInBytes")
{
    VoxelAsset1Bit asset;
    asset.setName("TestVoxel1Bit");
    CHECK(asset.getType() == "Voxel1Bit");
    REQUIRE(asset.getSizeInBytes() >= sizeof(VoxelAsset1Bit));

    auto svo = std::make_unique<CADacomb::SVO<bool>>(16, false);
    asset.setSVO(std::move(svo));
    REQUIRE(asset.getSizeInBytes() > sizeof(VoxelAsset1Bit));
}

TEST_CASE("VoxelAsset1Bit/JsonRoundTripWithResourceStore")
{
    VoxelAsset1Bit original;
    original.setName("VoxelBlock");
    auto svo = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(2, 3, 4), true);
    original.setSVO(std::move(svo));
    original.setAABB(CADacomb::AABB3(glm::dvec3(-4.0), glm::dvec3(4.0)));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".cadacombsvo"));

    VoxelAsset1Bit restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "VoxelBlock");
    CHECK(restored.getDimension() == 8u);
    CHECK(restored.getAABB().getMin() == glm::dvec3(-4.0));
    CHECK(restored.getAABB().getMax() == glm::dvec3(4.0));
    CHECK(restored.getSVO().getVoxel(glm::ivec3(2, 3, 4)));
    CHECK_FALSE(restored.getSVO().getVoxel(glm::ivec3(0, 0, 0)));
}
#endif
