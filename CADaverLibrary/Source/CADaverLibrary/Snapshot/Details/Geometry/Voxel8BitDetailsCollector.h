#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight dimension details for VoxelAsset8Bit.
class Voxel8BitDetailsCollector : public AssetDetailsCollector
{
  public:
    Voxel8BitDetailsCollector();
    virtual ~Voxel8BitDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
