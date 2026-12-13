#include "Database/Asset/Geometry/VoxelAsset8Bit.h"

#include "CADacomb/Volume/SVO/SVOFile.h"
#include "Database/Port/Target/ColorTableTargetPort.h"

#include <sstream>
#include <stdexcept>

VoxelAsset8Bit::VoxelAsset8Bit() {}

VoxelAsset8Bit::~VoxelAsset8Bit() {}

std::string VoxelAsset8Bit::getType() const
{
    return "Voxel8Bit";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> VoxelAsset8Bit::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = Asset::createPorts();
    ports.push_back(std::make_unique<ColorTableTargetPort>());
    return ports;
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
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported VoxelAsset8Bit version");
    }

    const nlohmann::json& minJson = assetData.at("BoundsMin");
    const nlohmann::json& maxJson = assetData.at("BoundsMax");
    aabb                          = CADacomb::AABB3(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                                    glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>()));

    std::string resourceKey = assetData.at("ResourceKey").get<std::string>();
    if (!resourceKey.empty())
    {
        std::vector<uint8_t>              bytes = resourceStore.read(resourceKey);
        std::istringstream                stream(std::string(bytes.begin(), bytes.end()), std::ios::binary);
        CADacomb::AABB3                   svoBounds;
        std::unique_ptr<CADacomb::AnySVO> loaded = CADacomb::SVOFile::load(stream, svoBounds);
        if (!loaded)
        {
            throw std::runtime_error("Failed to decode SVO resource: " + resourceKey);
        }
        auto* rawU8 = dynamic_cast<CADacomb::SVO<uint8_t>*>(loaded.get());
        if (!rawU8)
        {
            throw std::runtime_error("Expected UInt8 SVO for VoxelAsset8Bit: " + resourceKey);
        }
        loaded.release();
        svo = std::unique_ptr<CADacomb::SVO<uint8_t>>(rawU8);
        markModified();
    }
    else
    {
        svo.reset();
        markModified();
    }
}

#ifdef ISTESTPROJECT
#include "CADacomb/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"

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
