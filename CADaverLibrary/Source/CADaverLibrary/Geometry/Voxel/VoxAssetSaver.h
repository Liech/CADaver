#pragma once

#include "CADacomb/Math/Interpolation/ColorTable.h"
#include "Core/IO/AssetSaver.h"

// Saves a VoxelAsset (bool or uint8_t SVO) with an optional ColorTable into MagicaVoxel (.vox) format.
class VoxAssetSaver final : public AssetSaver
{
  public:
    VoxAssetSaver();
    explicit VoxAssetSaver(const CADacomb::Interpolation::ColorTable& colorTableInput);
    virtual ~VoxAssetSaver();

    virtual bool save(const Asset& asset, const Polyglot::Node& destination) const override;

  private:
    CADacomb::Interpolation::ColorTable colorTable;
};
