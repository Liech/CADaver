#include "Geometry/Voxel/VoxelAssetSaver.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Volume/SVO/SVOFile.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Core/Utility/IOValueGrabber.h"

#include <sstream>
#include <vector>

VoxelAssetSaver::VoxelAssetSaver() {}

VoxelAssetSaver::~VoxelAssetSaver() {}

bool VoxelAssetSaver::save(const Asset& asset, const Polyglot::Node& destination) const
{
    CADacomb::ProgressBar bar(2, "Saving SVO asset");
    if (bar.isCanceled())
    {
        return false;
    }

    std::ostringstream stream(std::ios::binary);
    if (const auto* voxel1 = dynamic_cast<const VoxelAsset1Bit*>(&asset))
    {
        if (!voxel1->hasSVO())
        {
            return false;
        }
        CADacomb::SVOFile::save(stream, voxel1->getSVO(), voxel1->getAABB());
    }
    else if (const auto* voxel8 = dynamic_cast<const VoxelAsset8Bit*>(&asset))
    {
        if (!voxel8->hasSVO())
        {
            return false;
        }
        CADacomb::SVOFile::save(stream, voxel8->getSVO(), voxel8->getAABB());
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

#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxelAssetSaver/RoundTripsSvoAndBounds")
{
    VoxelAsset1Bit asset;
    auto           svo = std::make_unique<CADacomb::SVO<bool>>(4, false);
    svo->setVoxel(glm::ivec3(1, 2, 3), true);
    asset.setSVO(std::move(svo));
    asset.setAABB(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(4.0)));

    std::vector<uint8_t> savedBytes;
    Polyglot::Node       destCallback(std::function<Polyglot::Node(const Polyglot::Node&)>(
      [&savedBytes](const Polyglot::Node& data) -> Polyglot::Node
      {
          savedBytes = data.asBinary();
          return Polyglot::Node(true);
      }));

    VoxelAssetSaver saver;
    REQUIRE(saver.save(asset, destCallback));
    REQUIRE_FALSE(savedBytes.empty());

    VoxelAssetLoader loader;
    auto             loadedBase = loader.load("TestVoxel", Polyglot::Node(savedBytes));
    auto             loaded     = std::dynamic_pointer_cast<VoxelAsset1Bit>(loadedBase);
    REQUIRE(loaded != nullptr);
    CHECK(loaded->getAABB().getMin() == glm::dvec3(0.0));
    CHECK(loaded->getAABB().getMax() == glm::dvec3(4.0));
    CHECK(loaded->getSVO().getVoxel(glm::ivec3(1, 2, 3)));
}
#endif
