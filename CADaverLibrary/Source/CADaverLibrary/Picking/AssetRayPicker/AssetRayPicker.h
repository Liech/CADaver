#pragma once

#include "CADacomb/Util/AABB3.h"
#include "CADacomb/Util/Ray.h"
#include "Picking/PickResult.h"
#include "Picking/RectSelectionContainment.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <set>

class Asset;
class SelectionFrustum;
class SelectionVisibilityBuffer;
class SubObjectSelection;

// Abstract base class for type-specific asset ray and frustum picking.
class AssetRayPicker
{
  public:
    AssetRayPicker();
    virtual ~AssetRayPicker();

    virtual CADacomb::AABB3                     getAABB(const Asset& asset) const                        = 0;
    virtual PickResult                          pick(const CADacomb::Ray& ray, const Asset& asset) const = 0;
    virtual bool                                supportsSubObjectFrustumPicking() const;
    virtual std::shared_ptr<SubObjectSelection> pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const;
    virtual void rasterizeForVisibility(const SelectionFrustum& localFrustum, const Asset& asset, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const;
    virtual std::shared_ptr<SubObjectSelection> buildVisibleSelection(const SelectionFrustum&  localFrustum,
                                                                      const Asset&             asset,
                                                                      RectSelectionContainment containment,
                                                                      const std::set<size_t>&  visibleSubObjects) const;
};
