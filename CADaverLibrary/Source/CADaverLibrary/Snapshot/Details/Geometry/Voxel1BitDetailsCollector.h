#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight dimension details for VoxelAsset1Bit.
class Voxel1BitDetailsCollector : public AssetDetailsCollector
{
  public:
    Voxel1BitDetailsCollector();
    virtual ~Voxel1BitDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
