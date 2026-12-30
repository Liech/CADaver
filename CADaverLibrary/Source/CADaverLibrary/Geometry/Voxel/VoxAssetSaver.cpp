#include "Geometry/Voxel/VoxAssetSaver.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Volume/VoxIO.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Voxel/Voxel8BitResource.h"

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

    const auto* voxelAsset = dynamic_cast<const Voxel8BitResource*>(&asset);
    if (!voxelAsset || !voxelAsset->hasSVO())
    {
        return false;
    }

    CADacomb::Interpolation::ColorTable effectivePalette = colorTable;
    if (effectivePalette.isEmpty())
    {
        effectivePalette.setColors({ CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f), CADacomb::Interpolation::Color(0.6f, 0.75f, 0.9f, 1.0f) });
    }

    std::vector<uint8_t> bytes = CADacomb::VoxIO::saveToBytes(voxelAsset->getSVO(), effectivePalette);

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
#include "CADacomb/Geometry/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"
#include "Geometry/Voxel/VoxAssetLoader.h"
#include "Region/BoxRegionAsset.h"
#include "Resources/ColorTable/ColorTableResource.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("VoxAssetSaver/RoundTripsVoxelAndColorTable")
{
    Voxel8BitResource asset;
    auto              svo = std::make_unique<CADacomb::SVO<uint8_t>>(4u, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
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
    REQUIRE(bundle.size() == 3);

    auto loadedBox   = std::dynamic_pointer_cast<BoxRegionAsset>(bundle[0]);
    auto loadedVoxel = std::dynamic_pointer_cast<Voxel8BitResource>(bundle[1]);
    auto loadedTable = std::dynamic_pointer_cast<ColorTableResource>(bundle[2]);
    REQUIRE(loadedBox != nullptr);
    REQUIRE(loadedVoxel != nullptr);
    REQUIRE(loadedTable != nullptr);
    CHECK(loadedVoxel->getSVO().getVoxel(glm::ivec3(0, 0, 0)) == 1u);
    CHECK(loadedVoxel->getSVO().getVoxel(glm::ivec3(1, 2, 1)) == 2u);
    CHECK(loadedTable->getColorTable().getColor(1).r == Catch::Approx(1.0f).margin(0.02f));
}
#endif
