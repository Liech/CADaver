#include "Geometry/Voxel/Voxel1BitResource.h"

#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "Physics/CollisionShape/CollisionShapeTargetPort.h"
#include "Region/Ports/VolumeSourcePort.h"
#include "Resources/Material/MaterialTargetPort.h"

#include <cassert>
#include <functional>
#include <map>
#include <sstream>

Voxel1BitResource::Voxel1BitResource()
{
    addPort(std::make_unique<VolumeSourcePort>());
    addPort(std::make_unique<MaterialTargetPort>());
    addPort(std::make_unique<CollisionShapeTargetPort>());
}

Voxel1BitResource::~Voxel1BitResource() {}

std::string Voxel1BitResource::getType() const
{
    return "Voxel1Bit";
}

std::string Voxel1BitResource::getDescription() const
{
    return "Asset: Voxel1Bit\nPurpose: Link-only 1-bit binary voxel volume. Sparse voxel octree storing occupied/empty voxels (SVO of bool) placed in 3D space by a host BoxRegionAsset via "
           "the Volume port.";
}

uint32_t Voxel1BitResource::getDimension() const
{
    return svo ? svo->getDimension() : 0u;
}

bool Voxel1BitResource::hasSVO() const
{
    return svo != nullptr;
}

const CADacomb::SVO<bool>& Voxel1BitResource::getSVO() const
{
    return *svo;
}

CADacomb::SVO<bool>& Voxel1BitResource::getSVO()
{
    return *svo;
}

void Voxel1BitResource::setSVO(std::unique_ptr<CADacomb::SVO<bool>> newSvo)
{
    svo = std::move(newSvo);
    markModified();
}

size_t Voxel1BitResource::getSizeInBytes() const
{
    size_t size = sizeof(Voxel1BitResource);
    size += getName().capacity();

    if (svo)
    {
        size += sizeof(CADacomb::SVO<bool>);
        size += svo->getRaw().capacity() * sizeof(CADacomb::SVONode<bool>);
        size += svo->getFreeBlocks().capacity() * sizeof(uint32_t);
    }

    return size;
}

Polyglot::Node Voxel1BitResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getDimension"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(getDimension())); });
    api["hasSVO"]       = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(hasSVO()); });
    return Polyglot::Node(api);
}

nlohmann::json Voxel1BitResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (svo != nullptr)
    {
        std::ostringstream stream(std::ios::binary);
        CADacomb::AABB3    unitBounds(glm::dvec3(0.0), glm::dvec3(static_cast<double>(getDimension())));
        CADacomb::SVOFile::save(stream, *svo, unitBounds);
        std::string          str = stream.str();
        std::vector<uint8_t> bytes(str.begin(), str.end());
        resourceKey = resourceStore.write(getId().toString() + ".cadacombsvo", bytes);
    }

    json["AssetData"] = {
        {     "Version",           1 },
        { "ResourceKey", resourceKey }
    };
    return json;
}

void Voxel1BitResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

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

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Voxel1BitResource/PortsAndSizeInBytes")
{
    Voxel1BitResource asset;
    asset.setName("TestVoxel1Bit");
    CHECK(asset.getType() == "Voxel1Bit");
    bool hasVolume   = false;
    bool hasOrigin   = false;
    bool hasChildren = false;
    for (const auto& port : asset.getPorts())
    {
        if (port->getType() == "Volume")
        {
            hasVolume = true;
        }
        if (port->getName() == "Origin")
        {
            hasOrigin = true;
        }
        if (port->getName() == "Children")
        {
            hasChildren = true;
        }
    }
    CHECK(hasVolume);
    CHECK_FALSE(hasOrigin);
    CHECK_FALSE(hasChildren);
    REQUIRE(asset.getSizeInBytes() >= sizeof(Voxel1BitResource));

    auto svo = std::make_unique<CADacomb::SVO<bool>>(16, false);
    asset.setSVO(std::move(svo));
    REQUIRE(asset.getSizeInBytes() > sizeof(Voxel1BitResource));
}

TEST_CASE("Voxel1BitResource/JsonRoundTripWithResourceStore")
{
    Voxel1BitResource original;
    original.setName("VoxelBlock");
    auto svo = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(2, 3, 4), true);
    original.setSVO(std::move(svo));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".cadacombsvo"));

    Voxel1BitResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "VoxelBlock");
    CHECK(restored.getDimension() == 8u);
    CHECK(restored.getSVO().getVoxel(glm::ivec3(2, 3, 4)));
    CHECK_FALSE(restored.getSVO().getVoxel(glm::ivec3(0, 0, 0)));
}
#endif
