#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"

// Sphere-tracing ray picker for SdfResource within a host BoxRegionAsset.
class SdfAssetRayPicker final : public AssetRayPicker
{
  public:
    SdfAssetRayPicker();
    virtual ~SdfAssetRayPicker();

    virtual void            setProject(const Project* project) override;
    virtual void            setRegion(const CADacomb::GUID& regionId) override;
    virtual CADacomb::AABB3 getAABB(const Asset& asset) const override;
    virtual PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;

  protected:
    static bool intersectAABBInterval(const CADacomb::Ray& ray, const CADacomb::AABB3& aabb, double& outNear, double& outFar);

  private:
    bool tryGetRegionBounds(CADacomb::AABB3& outBounds) const;

    const Project* project = nullptr;
    CADacomb::GUID regionId;
};
