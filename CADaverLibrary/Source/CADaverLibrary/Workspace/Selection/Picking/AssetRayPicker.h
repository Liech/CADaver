#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Workspace/Selection/Picking/RectSelectionContainment.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <set>

class Asset;
class Project;
class SelectionFrustum;
class SelectionVisibilityBuffer;
class SubObjectSelection;

// Abstract base class for type-specific asset ray and frustum picking.
class AssetRayPicker
{
  public:
    AssetRayPicker();
    virtual ~AssetRayPicker();

    // Optional context for pickers that must resolve linked assets (e.g. curves). Default ignores it.
    virtual void                                setProject(const Project* project);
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
