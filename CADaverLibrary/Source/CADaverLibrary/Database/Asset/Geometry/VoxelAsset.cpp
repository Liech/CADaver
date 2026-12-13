#include "Database/Asset/Geometry/VoxelAsset.h"

#include "CADacomb/Volume/SVO/SVOFile.h"
#include "Database/Port/Target/ColorTableTargetPort.h"
#include "Database/Port/Target/PhysicsTargetPort.h"

#include <sstream>
#include <stdexcept>

VoxelAsset::VoxelAsset() {}

VoxelAsset::~VoxelAsset() {}

std::string VoxelAsset::getType() const
{
    return "Voxel";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> VoxelAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = Asset::createPorts();
    ports.push_back(std::make_unique<PhysicsTargetPort>());
    ports.push_back(std::make_unique<ColorTableTargetPort>());
    return ports;
}

CADacomb::Datatype VoxelAsset::getDatatype() const
{
    return datatype;
}

uint32_t VoxelAsset::getDimension() const
{
    if (!svo)
    {
        return 0;
    }
    if (datatype == CADacomb::Datatype::UInt8)
    {
        return static_cast<const CADacomb::SVO<uint8_t>*>(svo.get())->getDimension();
    }
    return static_cast<const CADacomb::SVO<bool>*>(svo.get())->getDimension();
}

bool VoxelAsset::hasSVO() const
{
    return svo != nullptr;
}

const CADacomb::AnySVO& VoxelAsset::getAnySVO() const
{
    return *svo;
}

const CADacomb::SVO<bool>& VoxelAsset::getSVO() const
{
    return *static_cast<const CADacomb::SVO<bool>*>(svo.get());
}

CADacomb::SVO<bool>& VoxelAsset::getSVO()
{
    return *static_cast<CADacomb::SVO<bool>*>(svo.get());
}

const CADacomb::SVO<uint8_t>& VoxelAsset::getUInt8SVO() const
{
    return *static_cast<const CADacomb::SVO<uint8_t>*>(svo.get());
}

CADacomb::SVO<uint8_t>& VoxelAsset::getUInt8SVO()
{
    return *static_cast<CADacomb::SVO<uint8_t>*>(svo.get());
}

void VoxelAsset::setSVO(std::unique_ptr<CADacomb::SVO<bool>> newSvo)
{
    svo      = std::move(newSvo);
    datatype = CADacomb::Datatype::Bool;
    markModified();
}

void VoxelAsset::setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>> newSvo)
{
    svo      = std::move(newSvo);
    datatype = CADacomb::Datatype::UInt8;
    markModified();
}

void VoxelAsset::setAnySVO(std::unique_ptr<CADacomb::AnySVO> newSvo)
{
    if (!newSvo)
    {
        svo.reset();
        datatype = CADacomb::Datatype::Bool;
        markModified();
        return;
    }

    if (dynamic_cast<CADacomb::SVO<bool>*>(newSvo.get()) != nullptr)
    {
        datatype = CADacomb::Datatype::Bool;
    }
    else if (dynamic_cast<CADacomb::SVO<uint8_t>*>(newSvo.get()) != nullptr)
    {
        datatype = CADacomb::Datatype::UInt8;
    }
    else
    {
        throw std::runtime_error("Unsupported SVO datatype for VoxelAsset: " + newSvo->getType());
    }

    svo = std::move(newSvo);
    markModified();
}

const CADacomb::AABB3& VoxelAsset::getAABB() const
{
    return aabb;
}

void VoxelAsset::setAABB(const CADacomb::AABB3& newAABB)
{
    aabb = newAABB;
    markModified();
}

size_t VoxelAsset::getSizeInBytes() const
{
    size_t size = sizeof(VoxelAsset);
    size += getName().capacity();

    if (svo)
    {
        if (datatype == CADacomb::Datatype::UInt8)
        {
            const auto* u8Svo = static_cast<const CADacomb::SVO<uint8_t>*>(svo.get());
            size += sizeof(CADacomb::SVO<uint8_t>);
            size += u8Svo->getRaw().capacity() * sizeof(CADacomb::SVONode<uint8_t>);
            size += u8Svo->getFreeBlocks().capacity() * sizeof(uint32_t);
        }
        else
        {
            const auto* boolSvo = static_cast<const CADacomb::SVO<bool>*>(svo.get());
            size += sizeof(CADacomb::SVO<bool>);
            size += boolSvo->getRaw().capacity() * sizeof(CADacomb::SVONode<bool>);
            size += boolSvo->getFreeBlocks().capacity() * sizeof(uint32_t);
        }
    }

    return size;
}

nlohmann::json VoxelAsset::toJson(CADacomb::ResourceStore& resourceStore) const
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

void VoxelAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported VoxelAsset version");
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
        setAnySVO(std::move(loaded));
    }
    else
    {
        svo.reset();
        datatype = CADacomb::Datatype::Bool;
        markModified();
    }
}

#ifdef ISTESTPROJECT
#include "CADacomb/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxelAsset/getSizeInBytes")
{
    VoxelAsset asset;
    asset.setName("TestVoxel");
    CHECK(asset.getType() == "Voxel");
    REQUIRE(asset.getSizeInBytes() >= sizeof(VoxelAsset));

    auto svo = std::make_unique<CADacomb::SVO<bool>>(16, false);
    asset.setSVO(std::move(svo));
    REQUIRE(asset.getSizeInBytes() > sizeof(VoxelAsset));
}

TEST_CASE("VoxelAsset/JsonRoundTripWithResourceStore")
{
    VoxelAsset original;
    original.setName("VoxelBlock");
    auto svo = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(2, 3, 4), true);
    original.setSVO(std::move(svo));
    original.setAABB(CADacomb::AABB3(glm::dvec3(-4.0), glm::dvec3(4.0)));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".cadacombsvo"));

    VoxelAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "VoxelBlock");
    CHECK(restored.getDatatype() == CADacomb::Datatype::Bool);
    CHECK(restored.getAABB().getMin() == glm::dvec3(-4.0));
    CHECK(restored.getAABB().getMax() == glm::dvec3(4.0));
    CHECK(restored.getSVO().getVoxel(glm::ivec3(2, 3, 4)));
    CHECK_FALSE(restored.getSVO().getVoxel(glm::ivec3(0, 0, 0)));
}

TEST_CASE("VoxelAsset/UInt8JsonRoundTripWithResourceStore")
{
    VoxelAsset original;
    original.setName("ColoredVoxelBlock");
    auto svo = std::make_unique<CADacomb::SVO<uint8_t>>(8, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo->setVoxel(glm::ivec3(1, 2, 3), static_cast<uint8_t>(5));
    svo->setVoxel(glm::ivec3(6, 5, 4), static_cast<uint8_t>(42));
    original.setSVO(std::move(svo));
    original.setAABB(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    VoxelAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getDatatype() == CADacomb::Datatype::UInt8);
    CHECK(restored.getDimension() == 8);
    CHECK(restored.getUInt8SVO().getVoxel(glm::ivec3(1, 2, 3)) == 5);
    CHECK(restored.getUInt8SVO().getVoxel(glm::ivec3(6, 5, 4)) == 42);
    CHECK(restored.getUInt8SVO().getVoxel(glm::ivec3(0, 0, 0)) == 0);
}
#endif
