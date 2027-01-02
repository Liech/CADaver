#pragma once

#include "Workspace/Selection/Picking/AssetRayPickerFactory.h"
#include "Workspace/Selection/Picking/RectSelectionContainment.h"
#include "Workspace/Selection/Picking/RectSelectionVisibility.h"
#include "Workspace/Selection/SelectionEntry.h"

#include <vector>

namespace CADacomb
{
    class AABB3;
    class Ray;
}

struct PickResult;
class Project;
class SelectionFrustum;

// Performs CPU raycasting and frustum picking against project assets using coarse AABB culling and type-specific pickers.
class AssetPicker final
{
  public:
    AssetPicker();
    virtual ~AssetPicker();

    PickResult                  pickRay(const CADacomb::Ray& ray, const Project& project, double pixelSizeAtOrigin = 0.0, double pixelSizeSlope = 0.0) const;
    std::vector<SelectionEntry> pickFrustum(const SelectionFrustum& worldFrustum, const Project& project, RectSelectionContainment containment, RectSelectionVisibility visibility) const;

    static bool intersectAABB(const CADacomb::Ray& ray, const CADacomb::AABB3& aabb, double& outDistance);

  private:
    AssetRayPickerFactory factory;
};
