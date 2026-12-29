#pragma once

#include "Geometry/Curve/CurveKind.h"
#include "UI/Curve/CurveDrawOverlayAction.h"
#include "UI/Curve/CurveDrawPlane.h"

#include <cstddef>

// Compact viewport overlay for selecting curve primitive type, work plane, and finishing/cancelling drawing.
class CurveDrawOverlay final
{
  public:
    CurveDrawOverlay();
    virtual ~CurveDrawOverlay();

    CurveDrawOverlayAction render(CurveKind& kind, CurveDrawPlane& plane, double& planeOffset, bool& closed, bool& interpolate, size_t pointCount);
};
