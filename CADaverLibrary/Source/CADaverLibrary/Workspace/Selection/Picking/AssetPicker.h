#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Workspace/Selection/SelectionEntry.h"
#include "Workspace/Selection/Picking/AssetRayPickerFactory.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Workspace/Selection/Picking/RectSelectionContainment.h"
#include "Workspace/Selection/Picking/RectSelectionVisibility.h"

#include <vector>

class Project;
class SelectionFrustum;

// Performs CPU raycasting and frustum picking against project assets using coarse AABB culling and type-specific pickers.
class AssetPicker
{
  public:
    AssetPicker();
    virtual ~AssetPicker();

    PickResult                  pickRay(const CADacomb::Ray& ray, const Project& project) const;
    std::vector<SelectionEntry> pickFrustum(const SelectionFrustum& worldFrustum, const Project& project, RectSelectionContainment containment, RectSelectionVisibility visibility) const;

    static bool intersectAABB(const CADacomb::Ray& ray, const CADacomb::AABB3& aabb, double& outDistance);

  private:
    AssetRayPickerFactory factory;
};
