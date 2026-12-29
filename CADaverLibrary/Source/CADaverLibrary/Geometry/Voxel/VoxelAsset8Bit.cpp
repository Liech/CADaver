#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include <cassert>
#include <functional>
#include <map>

#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Resources/ColorTable/ColorTableTargetPort.h"
#include <cassert>

#include <cassert>
#include <sstream>
#include <stdexcept>

VoxelAsset8Bit::VoxelAsset8Bit()
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<ColorTableTargetPort>());
}

VoxelAsset8Bit::~VoxelAsset8Bit() {}

std::string VoxelAsset8Bit::getType() const
{
    return "Voxel8Bit";
}

std::string VoxelAsset8Bit::getDescription() const
{
    return "Asset: Voxel8Bit\nPurpose: 8-bit indexed voxel volume. Sparse voxel octree storing an 8-bit value per voxel (SVO of uint8), typically color table indices for multi-colored volumes.";
}

uint32_t VoxelAsset8Bit::getDimension() const
{
    return svo ? svo->getDimension() : 0u;
}

bool VoxelAsset8Bit::hasSVO() const
{
    return svo != nullptr;
}

const CADacomb::SVO<uint8_t>& VoxelAsset8Bit::getSVO() const
{
    return *svo;
}

CADacomb::SVO<uint8_t>& VoxelAsset8Bit::getSVO()
{
    return *svo;
}

void VoxelAsset8Bit::setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>> newSvo)
{
    svo = std::move(newSvo);
    markModified();
}

const CADacomb::AABB3& VoxelAsset8Bit::getAABB() const
{
    return aabb;
}

void VoxelAsset8Bit::setAABB(const CADacomb::AABB3& newAABB)
{
    aabb = newAABB;
    markModified();
}

size_t VoxelAsset8Bit::getSizeInBytes() const
{
    size_t size = sizeof(VoxelAsset8Bit);
    size += getName().capacity();

    if (svo)
    {
        size += sizeof(CADacomb::SVO<uint8_t>);
        size += svo->getRaw().capacity() * sizeof(CADacomb::SVONode<uint8_t>);
        size += svo->getFreeBlocks().capacity() * sizeof(uint32_t);
    }

    return size;
}

Polyglot::Node VoxelAsset8Bit::toAPI() const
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

nlohmann::json VoxelAsset8Bit::toJson(CADacomb::ResourceStore& resourceStore) const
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

void VoxelAsset8Bit::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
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
    std::unique_ptr<CADacomb::AnySVO> loaded = CADacomb::SVOFile::load(stream, svoBounds);
    CADacomb::SVO<uint8_t>&           u8Ref  = dynamic_cast<CADacomb::SVO<uint8_t>&>(*loaded);
    loaded.release();
    svo = std::unique_ptr<CADacomb::SVO<uint8_t>>(&u8Ref);
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Geometry/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxelAsset8Bit/getSizeInBytes")
{
    VoxelAsset8Bit asset;
    asset.setName("TestVoxel8Bit");
    CHECK(asset.getType() == "Voxel8Bit");
    REQUIRE(asset.getSizeInBytes() >= sizeof(VoxelAsset8Bit));

    auto svo = std::make_unique<CADacomb::SVO<uint8_t>>(16, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    asset.setSVO(std::move(svo));
    REQUIRE(asset.getSizeInBytes() > sizeof(VoxelAsset8Bit));
}

TEST_CASE("VoxelAsset8Bit/JsonRoundTripWithResourceStore")
{
    VoxelAsset8Bit original;
    original.setName("ColoredVoxelBlock");
    auto svo = std::make_unique<CADacomb::SVO<uint8_t>>(8, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo->setVoxel(glm::ivec3(1, 2, 3), static_cast<uint8_t>(5));
    svo->setVoxel(glm::ivec3(6, 5, 4), static_cast<uint8_t>(42));
    original.setSVO(std::move(svo));
    original.setAABB(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    VoxelAsset8Bit restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "ColoredVoxelBlock");
    CHECK(restored.getDimension() == 8u);
    CHECK(restored.getSVO().getVoxel(glm::ivec3(1, 2, 3)) == 5u);
    CHECK(restored.getSVO().getVoxel(glm::ivec3(6, 5, 4)) == 42u);
    CHECK(restored.getSVO().getVoxel(glm::ivec3(0, 0, 0)) == 0u);
}
#endif
