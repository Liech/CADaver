#pragma once

#include "Geometry/Triangulation/TriangulationRayPicker.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"

// Ray picker for TriangulationAsset.
class TriangulationAssetRayPicker final : public AssetRayPicker
{
  public:
    TriangulationAssetRayPicker();
    virtual ~TriangulationAssetRayPicker();

    virtual CADacomb::AABB3                     getAABB(const Asset& asset) const override;
    virtual PickResult                          pick(const CADacomb::Ray& ray, const Asset& asset) const override;
    virtual bool                                supportsSubObjectFrustumPicking() const override;
    virtual std::shared_ptr<SubObjectSelection> pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const override;
    virtual void rasterizeForVisibility(const SelectionFrustum& localFrustum, const Asset& asset, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const override;
    virtual std::shared_ptr<SubObjectSelection> buildVisibleSelection(const SelectionFrustum&  localFrustum,
                                                                      const Asset&             asset,
                                                                      RectSelectionContainment containment,
                                                                      const std::set<size_t>&  visibleSubObjects) const override;

  private:
    TriangulationRayPicker triangulationPicker;
};
