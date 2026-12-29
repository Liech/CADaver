#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

// Ray picker for RigidBodyAsset intersecting a small spherical handle around its origin.
class RigidBodyAssetRayPicker final : public AssetRayPicker
{
  public:
    RigidBodyAssetRayPicker();
    virtual ~RigidBodyAssetRayPicker();

    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;
};
