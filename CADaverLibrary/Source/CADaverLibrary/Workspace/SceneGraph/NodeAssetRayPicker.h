#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

// Ray picker for NodeAsset intersecting a small spherical handle around its origin.
class NodeAssetRayPicker final : public AssetRayPicker
{
  public:
    NodeAssetRayPicker();
    virtual ~NodeAssetRayPicker();

    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;
};
