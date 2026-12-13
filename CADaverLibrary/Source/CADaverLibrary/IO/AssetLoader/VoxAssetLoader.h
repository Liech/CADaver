#pragma once

#include "IO/AssetLoader/AssetLoader.h"

#include <memory>
#include <string>
#include <vector>

// Loads MagicaVoxel (.vox) files into a VoxelAsset (UInt8 SVO) bundled with its ColorTableResource.
class VoxAssetLoader : public AssetLoader
{
  public:
    VoxAssetLoader();
    virtual ~VoxAssetLoader();

    virtual std::shared_ptr<Asset>              load(const std::string& name, const Polyglot::Node& source) const override;
    virtual std::vector<std::shared_ptr<Asset>> loadBundle(const std::string& name, const Polyglot::Node& source) const override;
};
