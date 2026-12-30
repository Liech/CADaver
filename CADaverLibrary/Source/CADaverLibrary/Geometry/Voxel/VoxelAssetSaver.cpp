#include "Geometry/Voxel/VoxelAssetSaver.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"

#include <sstream>
#include <vector>

VoxelAssetSaver::VoxelAssetSaver() {}

VoxelAssetSaver::VoxelAssetSaver(const CADacomb::AABB3& bounds)
  : explicitBounds(bounds)
  , hasExplicitBounds(true)
{
}

VoxelAssetSaver::~VoxelAssetSaver() {}

bool VoxelAssetSaver::save(const Asset& asset, const Polyglot::Node& destination) const
{
    CADacomb::ProgressBar bar(2, "Saving SVO asset");
    if (bar.isCanceled())
    {
        return false;
    }

    std::ostringstream stream(std::ios::binary);
    if (const auto* voxel1 = dynamic_cast<const Voxel1BitResource*>(&asset))
    {
        if (!voxel1->hasSVO())
        {
            return false;
        }
        CADacomb::AABB3 bounds = hasExplicitBounds ? explicitBounds : CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(static_cast<double>(voxel1->getDimension())));
        CADacomb::SVOFile::save(stream, voxel1->getSVO(), bounds);
    }
    else if (const auto* voxel8 = dynamic_cast<const Voxel8BitResource*>(&asset))
    {
        if (!voxel8->hasSVO())
        {
            return false;
        }
        CADacomb::AABB3 bounds = hasExplicitBounds ? explicitBounds : CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(static_cast<double>(voxel8->getDimension())));
        CADacomb::SVOFile::save(stream, voxel8->getSVO(), bounds);
    }
    else
    {
        return false;
    }

    bar.addProgress(1);
    if (bar.isCanceled())
    {
        return false;
    }

    std::string          str = stream.str();
    std::vector<uint8_t> bytes(str.begin(), str.end());
    if (!IOValueGrabber::deliverBytes(destination, bytes))
    {
        return false;
    }

    bar.addProgress(1);
    return true;
}

#ifdef ISTESTPROJECT
#include "Geometry/Voxel/VoxelAssetLoader.h"
#include "Region/BoxRegionAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxelAssetSaver/RoundTripsSvoAndBounds")
{
    Voxel1BitResource asset;
    auto              svo = std::make_unique<CADacomb::SVO<bool>>(4, false);
    svo->setVoxel(glm::ivec3(1, 2, 3), true);
    asset.setSVO(std::move(svo));

    CADacomb::AABB3      bounds(glm::dvec3(-1.0), glm::dvec3(3.0));
    std::vector<uint8_t> savedBytes;
    Polyglot::Node       destCallback(std::function<Polyglot::Node(const Polyglot::Node&)>(
      [&savedBytes](const Polyglot::Node& data) -> Polyglot::Node
      {
          savedBytes = data.asBinary();
          return Polyglot::Node(true);
      }));

    VoxelAssetSaver saver(bounds);
    REQUIRE(saver.save(asset, destCallback));
    REQUIRE_FALSE(savedBytes.empty());

    VoxelAssetLoader loader;
    auto             bundle = loader.loadBundle("TestVoxel", Polyglot::Node(savedBytes));
    REQUIRE(bundle.size() == 2);
    auto loadedBox   = std::dynamic_pointer_cast<BoxRegionAsset>(bundle[0]);
    auto loadedVoxel = std::dynamic_pointer_cast<Voxel1BitResource>(bundle[1]);
    REQUIRE(loadedBox != nullptr);
    REQUIRE(loadedVoxel != nullptr);
    CHECK(loadedBox->getBounds().getMin() == glm::dvec3(-1.0));
    CHECK(loadedBox->getBounds().getMax() == glm::dvec3(3.0));
    CHECK(loadedVoxel->getSVO().getVoxel(glm::ivec3(1, 2, 3)));
}
#endif
