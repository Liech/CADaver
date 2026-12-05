#pragma once

#include "CADacomb/Util/AABB3.h"
#include "CADacomb/Util/Ray.h"
#include "Database/Selection/SelectionEntry.h"
#include "Picking/AssetRayPicker/AssetRayPickerFactory.h"
#include "Picking/PickResult.h"
#include "Picking/RectSelectionContainment.h"
#include "Picking/RectSelectionVisibility.h"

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
