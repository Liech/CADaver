#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

// Sphere-tracing ray picker for SdfAsset.
class SdfAssetRayPicker final : public AssetRayPicker
{
  public:
    SdfAssetRayPicker();
    virtual ~SdfAssetRayPicker();

    virtual CADacomb::AABB3 getAABB(const Asset& asset) const override;
    virtual PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;

  protected:
    static bool intersectAABBInterval(const CADacomb::Ray& ray, const CADacomb::AABB3& aabb, double& outNear, double& outFar);
};
