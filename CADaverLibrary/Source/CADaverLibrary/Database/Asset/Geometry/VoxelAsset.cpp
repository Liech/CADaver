#include "Database/Asset/Geometry/VoxelAsset.h"

#include "CADacomb/Volume/SVO/SVOFile.h"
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
    return ports;
}

const CADacomb::SVO<bool>& VoxelAsset::getSVO() const
{
    return *svo;
}

CADacomb::SVO<bool>& VoxelAsset::getSVO()
{
    return *svo;
}

void VoxelAsset::setSVO(std::unique_ptr<CADacomb::SVO<bool>> newSvo)
{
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
        size += sizeof(CADacomb::SVO<bool>);
        size += svo->getRaw().capacity() * sizeof(CADacomb::SVONode<bool>);
        size += svo->getFreeBlocks().capacity() * sizeof(uint32_t);
    }

    return size;
}

nlohmann::json VoxelAsset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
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

void VoxelAsset::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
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
        std::vector<uint8_t>                 bytes = resourceStore.read(resourceKey);
        std::istringstream                   stream(std::string(bytes.begin(), bytes.end()), std::ios::binary);
        CADacomb::AABB3                      svoBounds;
        std::unique_ptr<CADacomb::SVO<bool>> loaded = CADacomb::SVOFile::load<bool>(stream, svoBounds);
        if (!loaded)
        {
            throw std::runtime_error("Failed to decode SVO resource: " + resourceKey);
        }
        svo = std::move(loaded);
    }
    else
    {
        svo.reset();
    }

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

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

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".cadacombsvo"));

    VoxelAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "VoxelBlock");
    CHECK(restored.getAABB().getMin() == glm::dvec3(-4.0));
    CHECK(restored.getAABB().getMax() == glm::dvec3(4.0));
    CHECK(restored.getSVO().getVoxel(glm::ivec3(2, 3, 4)));
    CHECK_FALSE(restored.getSVO().getVoxel(glm::ivec3(0, 0, 0)));
}
#endif
