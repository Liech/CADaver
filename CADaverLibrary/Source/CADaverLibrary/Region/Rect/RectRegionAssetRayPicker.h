#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

#include <glm/glm.hpp>

// Ray picker that hits the 4 wireframe edges of a RectRegionAsset while leaving its interior transparent to clicks.
class RectRegionAssetRayPicker final : public AssetRayPicker
{
  public:
    RectRegionAssetRayPicker();
    virtual ~RectRegionAssetRayPicker();

    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& localRay, const Asset& asset) const override;

  private:
    static double raySegmentDistance(const CADacomb::Ray& ray, const glm::dvec3& segA, const glm::dvec3& segB, double& outRayT, glm::dvec3& outClosestSegPoint);
};
