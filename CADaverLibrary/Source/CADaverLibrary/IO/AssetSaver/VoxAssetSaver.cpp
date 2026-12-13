#include "IO/AssetSaver/VoxAssetSaver.h"

#include "CADacomb/Util/ProgressBar.h"
#include "CADacomb/Volume/MagicaVox/VoxIO.h"
#include "CADacomb/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"
#include "Database/Asset/Geometry/VoxelAsset.h"
#include "Utility/IOValueGrabber.h"

#include <cstdint>
#include <vector>

VoxAssetSaver::VoxAssetSaver() {}

VoxAssetSaver::VoxAssetSaver(const CADacomb::Interpolation::ColorTable& colorTableInput)
  : colorTable(colorTableInput)
{
}

VoxAssetSaver::~VoxAssetSaver() {}

bool VoxAssetSaver::save(const Asset& asset, const Polyglot::Node& destination) const
{
    CADacomb::ProgressBar bar(2, "Saving MagicaVoxel asset");
    if (bar.isCanceled())
    {
        return false;
    }

    const auto& voxelAsset = static_cast<const VoxelAsset&>(asset);
    if (!voxelAsset.hasSVO())
    {
        return false;
    }

    CADacomb::Interpolation::ColorTable effectivePalette = colorTable;
    if (effectivePalette.isEmpty())
    {
        effectivePalette.setColors({ CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f), CADacomb::Interpolation::Color(0.6f, 0.75f, 0.9f, 1.0f) });
    }

    std::vector<uint8_t> bytes;
    if (voxelAsset.getDatatype() == CADacomb::Datatype::UInt8)
    {
        bytes = CADacomb::VoxIO::saveToBytes(voxelAsset.getUInt8SVO(), effectivePalette);
    }
    else
    {
        const CADacomb::SVO<bool>& boolSvo = voxelAsset.getSVO();
        CADacomb::SVO<uint8_t>     u8Svo(boolSvo.getDimension(), static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
        boolSvo.traverseLeaves(
          [&](const CADacomb::SVONode<bool>& node, const glm::ivec3& offset, uint32_t nodeDim, int)
          {
              if (!node.value)
              {
                  return;
              }
              for (uint32_t dz = 0u; dz < nodeDim; dz++)
              {
                  for (uint32_t dy = 0u; dy < nodeDim; dy++)
                  {
                      for (uint32_t dx = 0u; dx < nodeDim; dx++)
                      {
                          u8Svo.setVoxel(offset + glm::ivec3(static_cast<int>(dx), static_cast<int>(dy), static_cast<int>(dz)), static_cast<uint8_t>(1));
                      }
                  }
              }
          });
        bytes = CADacomb::VoxIO::saveToBytes(u8Svo, effectivePalette);
    }

    bar.addProgress(1);
    if (bytes.empty() || bar.isCanceled())
    {
        return false;
    }

    if (!IOValueGrabber::deliverBytes(destination, bytes))
    {
        return false;
    }

    bar.addProgress(1);
    return true;
}

#ifdef ISTESTPROJECT
#include "Database/Asset/Resource/ColorTableResource.h"
#include "IO/AssetLoader/VoxAssetLoader.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxAssetSaver/RoundTripsVoxelAndColorTable")
{
    VoxelAsset asset;
    auto       svo = std::make_unique<CADacomb::SVO<uint8_t>>(4u, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo->setVoxel(glm::ivec3(0, 0, 0), static_cast<uint8_t>(1));
    svo->setVoxel(glm::ivec3(1, 2, 1), static_cast<uint8_t>(2));
    asset.setSVO(std::move(svo));

    CADacomb::Interpolation::ColorTable palette(
      { CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f), CADacomb::Interpolation::Color::fromSRGB(1.0f, 0.0f, 0.0f, 1.0f), CADacomb::Interpolation::Color::fromSRGB(0.0f, 0.5f, 1.0f, 1.0f) });

    std::vector<uint8_t> savedBytes;
    Polyglot::Node       destCallback(std::function<Polyglot::Node(const Polyglot::Node&)>(
      [&savedBytes](const Polyglot::Node& data) -> Polyglot::Node
      {
          savedBytes = data.asBinary();
          return Polyglot::Node(true);
      }));

    VoxAssetSaver saver(palette);
    REQUIRE(saver.save(asset, destCallback));
    REQUIRE_FALSE(savedBytes.empty());

    VoxAssetLoader loader;
    auto           bundle = loader.loadBundle("SavedVox", Polyglot::Node(savedBytes));
    REQUIRE(bundle.size() == 2);

    auto loadedVoxel = std::dynamic_pointer_cast<VoxelAsset>(bundle[0]);
    auto loadedTable = std::dynamic_pointer_cast<ColorTableResource>(bundle[1]);
    REQUIRE(loadedVoxel != nullptr);
    REQUIRE(loadedTable != nullptr);
    CHECK(loadedVoxel->getDatatype() == CADacomb::Datatype::UInt8);
    CHECK(loadedVoxel->getUInt8SVO().getVoxel(glm::ivec3(0, 0, 0)) == 1u);
    CHECK(loadedVoxel->getUInt8SVO().getVoxel(glm::ivec3(1, 2, 1)) == 2u);
    CHECK(loadedTable->getColorTable().getColor(1).r == Catch::Approx(1.0f).margin(0.02f));
}
#endif
