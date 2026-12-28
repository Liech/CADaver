#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Geometry/Curve/CurveKind.h"
#include "UI/Curve/CurveDrawOverlay.h"
#include "UI/Curve/CurveDrawPlane.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <vector>

class Defer;
class GatedDatabase;
class Workspace;

// Interactive viewport controller for drawing 3D lines, polylines, rectangles, circles, and splines on work planes or CAD faces.
class CurveDrawController
{
  public:
    CurveDrawController();
    virtual ~CurveDrawController();

    void activate(CurveKind initialKind = CurveKind::Spline);
    void activateOnPlane(const glm::dvec3& originWorld, const glm::dvec3& normalWorld, CurveKind initialKind = CurveKind::Rectangle);
    void deactivate();
    bool isActive() const;

    void render(GatedDatabase& gatedDatabase, Workspace& workspace, Defer& defer, const Vulcant::Toolkit::SceneData& sceneData);

  private:
    void getActivePlane(glm::dvec3& outOrigin, glm::dvec3& outNormal, glm::dvec3& outXAxis, glm::dvec3& outYAxis) const;
    bool intersectWorkPlane(const glm::vec2& mousePos, const Vulcant::Toolkit::SceneData& sceneData, glm::dvec3& outPoint) const;
    bool projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;
    void drawPreview(const Vulcant::Toolkit::SceneData& sceneData, bool hasHover, const glm::dvec3& hoverPoint) const;
    void commitCurve(GatedDatabase& gatedDatabase, Workspace& workspace, Defer& defer, const std::vector<glm::dvec3>& controlPoints, bool commitClosed);

    CurveDrawOverlay        overlay;
    CurveKind               curveKind    = CurveKind::Spline;
    CurveDrawPlane          planeMode    = CurveDrawPlane::XY;
    glm::dvec3              customOrigin = glm::dvec3(0.0);
    glm::dvec3              customNormal = glm::dvec3(0.0, 0.0, 1.0);
    double                  planeOffset  = 0.0;
    std::vector<glm::dvec3> placedPoints;
    bool                    closed      = false;
    bool                    interpolate = true;
    bool                    active      = false;
};
