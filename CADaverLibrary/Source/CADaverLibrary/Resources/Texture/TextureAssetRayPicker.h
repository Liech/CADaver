#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"

class Project;

// Ray picker and local AABB provider for TextureResource instances hosted inside a RectRegionAsset.
class TextureAssetRayPicker final : public AssetRayPicker
{
  public:
    TextureAssetRayPicker();
    virtual ~TextureAssetRayPicker();

    void            setProject(const Project* project) override;
    void            setRegion(const CADacomb::GUID& regionId) override;
    CADacomb::AABB3 getAABB(const Asset& asset) const override;
    PickResult      pick(const CADacomb::Ray& ray, const Asset& asset) const override;

  private:
    const Project* project = nullptr;
    CADacomb::GUID regionId;
};
