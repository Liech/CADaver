#include "Geometry/Voxel/Voxel8BitResource.h"

#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "Region/Ports/VolumeSourcePort.h"
#include "Resources/ColorTable/ColorTableTargetPort.h"

#include <cassert>
#include <functional>
#include <map>
#include <sstream>

Voxel8BitResource::Voxel8BitResource()
{
    addPort(std::make_unique<VolumeSourcePort>());
    addPort(std::make_unique<ColorTableTargetPort>());
}

Voxel8BitResource::~Voxel8BitResource() {}

std::string Voxel8BitResource::getType() const
{
    return "Voxel8Bit";
}

std::string Voxel8BitResource::getDescription() const
{
    return "Asset: Voxel8Bit\nPurpose: Link-only 8-bit indexed voxel volume. Sparse voxel octree storing an 8-bit value per voxel (SVO of uint8) placed in 3D space by a host BoxRegionAsset "
           "via the Volume port.";
}

uint32_t Voxel8BitResource::getDimension() const
{
    return svo ? svo->getDimension() : 0u;
}

bool Voxel8BitResource::hasSVO() const
{
    return svo != nullptr;
}

const CADacomb::SVO<uint8_t>& Voxel8BitResource::getSVO() const
{
    return *svo;
}

CADacomb::SVO<uint8_t>& Voxel8BitResource::getSVO()
{
    return *svo;
}

void Voxel8BitResource::setSVO(std::unique_ptr<CADacomb::SVO<uint8_t>> newSvo)
{
    svo = std::move(newSvo);
    markModified();
}

size_t Voxel8BitResource::getSizeInBytes() const
{
    size_t size = sizeof(Voxel8BitResource);
    size += getName().capacity();

    if (svo)
    {
        size += sizeof(CADacomb::SVO<uint8_t>);
        size += svo->getRaw().capacity() * sizeof(CADacomb::SVONode<uint8_t>);
        size += svo->getFreeBlocks().capacity() * sizeof(uint32_t);
    }

    return size;
}

Polyglot::Node Voxel8BitResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getDimension"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(getDimension())); });
    api["hasSVO"]       = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(hasSVO()); });
    return Polyglot::Node(api);
}

nlohmann::json Voxel8BitResource::toJson(CADacomb::ResourceStore& resourceStore) const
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

void Voxel8BitResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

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

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Voxel8BitResource/PortsAndSizeInBytes")
{
    Voxel8BitResource asset;
    asset.setName("TestVoxel8Bit");
    CHECK(asset.getType() == "Voxel8Bit");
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
    REQUIRE(asset.getSizeInBytes() >= sizeof(Voxel8BitResource));

    auto svo = std::make_unique<CADacomb::SVO<uint8_t>>(16, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    asset.setSVO(std::move(svo));
    REQUIRE(asset.getSizeInBytes() > sizeof(Voxel8BitResource));
}

TEST_CASE("Voxel8BitResource/JsonRoundTripWithResourceStore")
{
    Voxel8BitResource original;
    original.setName("ColoredVoxelBlock");
    auto svo = std::make_unique<CADacomb::SVO<uint8_t>>(8, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo->setVoxel(glm::ivec3(1, 2, 3), static_cast<uint8_t>(5));
    svo->setVoxel(glm::ivec3(6, 5, 4), static_cast<uint8_t>(42));
    original.setSVO(std::move(svo));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    Voxel8BitResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "ColoredVoxelBlock");
    CHECK(restored.getDimension() == 8u);
    CHECK(restored.getSVO().getVoxel(glm::ivec3(1, 2, 3)) == 5u);
    CHECK(restored.getSVO().getVoxel(glm::ivec3(6, 5, 4)) == 42u);
    CHECK(restored.getSVO().getVoxel(glm::ivec3(0, 0, 0)) == 0u);
}
#endif
