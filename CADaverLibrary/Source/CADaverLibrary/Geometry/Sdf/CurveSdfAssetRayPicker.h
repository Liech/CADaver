#pragma once

#include "Geometry/Sdf/SdfAssetRayPicker.h"

// Sphere-tracing ray picker for CurveSdfAsset. Needs the Project to resolve linked curves into an evaluable formula.
class CurveSdfAssetRayPicker : public SdfAssetRayPicker
{
  public:
    CurveSdfAssetRayPicker();
    virtual ~CurveSdfAssetRayPicker();

    virtual void            setProject(const Project* project) override;
    virtual CADacomb::AABB3 getAABB(const Asset& asset) const override;
    virtual PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;

  private:
    const Project* project = nullptr;
};
