#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

#include <glm/glm.hpp>

// Edge-only ray picker for BoxRegionAsset so objects inside the region remain clickable.
class BoxRegionAssetRayPicker final : public AssetRayPicker
{
  public:
    BoxRegionAssetRayPicker();
    virtual ~BoxRegionAssetRayPicker();

    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& localRay, const Asset& asset) const override;

  private:
    static double raySegmentDistance(const CADacomb::Ray& ray, const glm::dvec3& segA, const glm::dvec3& segB, double& outRayT, glm::dvec3& outClosestSegPoint);
};
