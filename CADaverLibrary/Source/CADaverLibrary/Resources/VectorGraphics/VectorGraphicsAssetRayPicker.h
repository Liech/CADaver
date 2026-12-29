#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

// Ray picker and AABB provider for VectorGraphicsAsset instances on their local XY plane.
class VectorGraphicsAssetRayPicker final : public AssetRayPicker
{
  public:
    VectorGraphicsAssetRayPicker();
    virtual ~VectorGraphicsAssetRayPicker();

    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;
};
