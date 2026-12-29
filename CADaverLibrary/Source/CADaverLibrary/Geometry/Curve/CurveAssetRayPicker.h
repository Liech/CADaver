#pragma once

#include "Workspace/Selection/Picking/AssetRayPicker.h"

#include <glm/glm.hpp>

// Ray picker for CurveAsset using closest ray-to-polyline-segment distance against sampled curve points.
class CurveAssetRayPicker final : public AssetRayPicker
{
  public:
    CurveAssetRayPicker();
    virtual ~CurveAssetRayPicker();

    virtual CADacomb::AABB3 getAABB(const Asset& asset) const override;
    virtual PickResult      pick(const CADacomb::Ray& localRay, const Asset& asset) const override;

  private:
    static double raySegmentDistance(const CADacomb::Ray& ray, const glm::dvec3& segA, const glm::dvec3& segB, double& outRayT, glm::dvec3& outClosestSegPoint);
};
