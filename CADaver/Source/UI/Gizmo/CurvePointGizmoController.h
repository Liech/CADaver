#pragma once

#include "CADacomb/Util/GUID.h"
#include "Database/Asset/Geometry/CurveKind.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <vector>

class GatedDatabase;
class UndoStack;

// Drives clickable 3D control-point handles and an ImGuizmo translate handle for editing CurveAsset points freely in 3D space.
class CurvePointGizmoController
{
  public:
    CurvePointGizmoController();
    virtual ~CurvePointGizmoController();

    void activate(const CADacomb::GUID& curveAssetGuid);
    void deactivate();
    bool isActive() const;

    void render(GatedDatabase& gatedDatabase, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData);

  private:
    void refresh(GatedDatabase& gatedDatabase, UndoStack& undoStack);
    void commitPoints(GatedDatabase& gatedDatabase, UndoStack& undoStack, bool includeFlags);
    void recordUndoSizes(UndoStack& undoStack);
    bool projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;

    CADacomb::GUID          assetGuid;
    CADacomb::GUID          dragMergeGuid;
    CurveKind               curveKind = CurveKind::Spline;
    std::vector<glm::dvec3> controlPoints;
    glm::dmat4              assetTransform = glm::dmat4(1.0);
    size_t                  selectedIndex  = 0;
    size_t                  undoCount      = 0;
    size_t                  redoCount      = 0;
    bool                    closed         = false;
    bool                    interpolate    = true;
    bool                    active         = false;
    bool                    needsRefresh   = false;
    bool                    dragging       = false;
};
