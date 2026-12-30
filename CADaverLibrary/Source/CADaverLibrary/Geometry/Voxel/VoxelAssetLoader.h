#pragma once

#include "Core/IO/AssetLoader.h"

#include <memory>
#include <string>
#include <vector>

// Loads SVO voxel files or byte streams into a BoxRegionAsset bundled with a Voxel1BitResource or Voxel8BitResource.
class VoxelAssetLoader final : public AssetLoader
{
  public:
    VoxelAssetLoader();
    virtual ~VoxelAssetLoader();

    virtual std::shared_ptr<Asset>              load(const std::string& name, const Polyglot::Node& source) const override;
    virtual std::vector<std::shared_ptr<Asset>> loadBundle(const std::string& name, const Polyglot::Node& source) const override;
};
