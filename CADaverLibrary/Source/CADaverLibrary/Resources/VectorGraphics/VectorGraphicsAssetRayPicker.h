#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"

class Project;

// Ray picker and AABB provider for VectorGraphicsResource instances hosted inside a RectRegionAsset.
class VectorGraphicsAssetRayPicker final : public AssetRayPicker
{
  public:
    VectorGraphicsAssetRayPicker();
    virtual ~VectorGraphicsAssetRayPicker();

    void            setProject(const Project* project) override;
    void            setRegion(const CADacomb::GUID& regionId) override;
    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;

  private:
    const Project* project = nullptr;
    CADacomb::GUID regionId;
};
