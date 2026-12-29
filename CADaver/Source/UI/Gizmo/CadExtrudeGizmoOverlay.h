#pragma once

#include "UI/Gizmo/CadExtrudeOverlayAction.h"

#include <cstddef>

// Compact viewport overlay for controlling CAD face extrusion distance and confirming or cancelling.
class CadExtrudeGizmoOverlay final
{
  public:
    CadExtrudeGizmoOverlay();
    virtual ~CadExtrudeGizmoOverlay();

    CadExtrudeOverlayAction render(size_t faceCount, double& distance);
};
