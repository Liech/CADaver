#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "Core/IO/AssetSaver.h"

// Saves a Voxel1BitResource or Voxel8BitResource to an SVO file or byte stream callback.
class VoxelAssetSaver final : public AssetSaver
{
  public:
    VoxelAssetSaver();
    explicit VoxelAssetSaver(const CADacomb::AABB3& bounds);
    virtual ~VoxelAssetSaver();

    virtual bool save(const Asset& asset, const Polyglot::Node& destination) const override;

  private:
    CADacomb::AABB3 explicitBounds;
    bool            hasExplicitBounds = false;
};
