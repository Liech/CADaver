#pragma once

#include "Core/IO/AssetLoader.h"

#include <memory>
#include <string>
#include <vector>

// Loads MagicaVoxel (.vox) files into a BoxRegionAsset bundled with Voxel8BitResource and optional ColorTableResource.
class VoxAssetLoader final : public AssetLoader
{
  public:
    VoxAssetLoader();
    virtual ~VoxAssetLoader();

    virtual std::shared_ptr<Asset>              load(const std::string& name, const Polyglot::Node& source) const override;
    virtual std::vector<std::shared_ptr<Asset>> loadBundle(const std::string& name, const Polyglot::Node& source) const override;
};
