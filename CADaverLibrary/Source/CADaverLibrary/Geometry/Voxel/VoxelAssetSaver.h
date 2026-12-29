#pragma once

#include "Core/IO/AssetSaver.h"

// Saves a VoxelAsset to an SVO file or byte stream callback.
class VoxelAssetSaver final : public AssetSaver
{
  public:
    VoxelAssetSaver();
    virtual ~VoxelAssetSaver();

    virtual bool save(const Asset& asset, const Polyglot::Node& destination) const override;
};
