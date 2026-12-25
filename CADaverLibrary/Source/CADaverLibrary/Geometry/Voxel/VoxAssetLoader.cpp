#include "Geometry/Voxel/VoxAssetLoader.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Volume/MagicaVox/VoxSceneData.h"
#include "CADacomb/Geometry/Volume/MagicaVox/VoxIO.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Core/Utility/IOValueGrabber.h"

#include <vector>

VoxAssetLoader::VoxAssetLoader() {}

VoxAssetLoader::~VoxAssetLoader() {}

std::shared_ptr<Asset> VoxAssetLoader::load(const std::string& name, const Polyglot::Node& source) const
{
    std::vector<std::shared_ptr<Asset>> bundle = loadBundle(name, source);
    if (bundle.empty())
    {
        return nullptr;
    }
    return bundle.front();
}

std::vector<std::shared_ptr<Asset>> VoxAssetLoader::loadBundle(const std::string& name, const Polyglot::Node& source) const
{
    CADacomb::ProgressBar bar(3, "Loading MagicaVoxel asset");

    std::vector<uint8_t> bytes = IOValueGrabber::grabBytes(source);
    bar.addProgress(1);
    if (bytes.empty() || bar.isCanceled())
    {
        return {};
    }

    CADacomb::VoxSceneData sceneData = CADacomb::VoxIO::loadFromBytes(bytes);
    bar.addProgress(1);
    if (!sceneData.hasSVO() || bar.isCanceled())
    {
        return {};
    }

    auto voxelAsset = std::make_shared<VoxelAsset8Bit>();
    voxelAsset->setName(name);
    voxelAsset->setSVO(std::move(sceneData.svo));
    voxelAsset->setAABB(sceneData.aabb);

    std::vector<std::shared_ptr<Asset>> bundle;
    bundle.push_back(voxelAsset);

    if (!sceneData.colorTable.isEmpty())
    {
        auto colorTableResource = std::make_shared<ColorTableResource>();
        colorTableResource->setName(name + " Palette");
        colorTableResource->setColorTable(sceneData.colorTable);
        bundle.push_back(colorTableResource);
    }

    bar.addProgress(1);
    return bundle;
}
