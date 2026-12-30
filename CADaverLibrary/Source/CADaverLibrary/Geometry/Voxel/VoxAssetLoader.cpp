#include "Geometry/Voxel/VoxAssetLoader.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Volume/VoxIO.h"
#include "CADacomb/Geometry/Volume/VoxSceneData.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Region/BoxRegionAsset.h"
#include "Resources/ColorTable/ColorTableResource.h"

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

    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setName(name);
    boxRegion->setBounds(sceneData.aabb);

    auto voxelResource = std::make_shared<Voxel8BitResource>();
    voxelResource->setName(name);
    voxelResource->setSVO(std::move(sceneData.svo));

    std::vector<std::shared_ptr<Asset>> bundle;
    bundle.push_back(boxRegion);
    bundle.push_back(voxelResource);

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
