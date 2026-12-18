#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Workspace/Selection/Picking/RectSelectionContainment.h"

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <set>
#include <string>

namespace CADacomb
{
    class Triangulation;
}

class SelectionFrustum;
class SelectionVisibilityBuffer;
class SubObjectSelection;

// Performs ray and frustum intersection queries against a CADacomb::Triangulation.
class TriangulationRayPicker
{
  public:
    TriangulationRayPicker();
    virtual ~TriangulationRayPicker();

    CADacomb::AABB3                     getAABB(const CADacomb::Triangulation& triangulation) const;
    PickResult                          pick(const CADacomb::Ray& ray, const CADacomb::Triangulation& triangulation, const CADacomb::GUID& assetGuid, const std::string& assetType) const;
    std::shared_ptr<SubObjectSelection> pickFrustum(const SelectionFrustum& localFrustum, const CADacomb::Triangulation& triangulation, RectSelectionContainment containment) const;
    void rasterizeForVisibility(const SelectionFrustum& localFrustum, const CADacomb::Triangulation& triangulation, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const;
    std::shared_ptr<SubObjectSelection> buildVisibleSelection(const SelectionFrustum&        localFrustum,
                                                              const CADacomb::Triangulation& triangulation,
                                                              RectSelectionContainment       containment,
                                                              const std::set<size_t>&        visibleSubObjects) const;

  private:
    bool intersectTriangle(const CADacomb::Ray& ray, const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2, double& outDistance) const;
};
