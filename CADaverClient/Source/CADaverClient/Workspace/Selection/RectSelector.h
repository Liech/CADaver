#pragma once

#include "CADaverClient/Workspace/Selection/SelectionMode.h"
#include "Workspace/Selection/Picking/RectSelectionContainment.h"
#include "Workspace/Selection/Picking/RectSelectionVisibility.h"

#include <cstddef>
#include <glm/glm.hpp>

class Project;
class Selection;

// Performs 2D screen-space rectangle picking against a Project and applies the result to a Selection.
class RectSelector
{
  public:
    RectSelector();
    virtual ~RectSelector();

    size_t select(const glm::dmat4&        viewProjection,
                  const glm::dvec2&        rectMin,
                  const glm::dvec2&        rectMax,
                  const Project&           project,
                  RectSelectionContainment containment,
                  RectSelectionVisibility  visibility,
                  SelectionMode            mode,
                  Selection&               selection) const;
};
