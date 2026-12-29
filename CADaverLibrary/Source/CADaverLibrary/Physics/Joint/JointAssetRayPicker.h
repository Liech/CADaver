#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

// Ray picker for JointAsset using a local bounding sphere around the joint anchor.
class JointAssetRayPicker final : public AssetRayPicker
{
  public:
    JointAssetRayPicker();
    virtual ~JointAssetRayPicker();

    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;
};
