#pragma once

#include "Workspace/Selection/Picking/RectSelectionContainment.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <set>

namespace CADacomb
{
    class AABB3;
    class GUID;
    class Ray;
}

struct PickResult;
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
    virtual void                                setRegion(const CADacomb::GUID& regionId);
    virtual void                                setPickPixelScale(double worldUnitsPerPixelAtOrigin, double worldUnitsPerPixelPerDistance);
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
