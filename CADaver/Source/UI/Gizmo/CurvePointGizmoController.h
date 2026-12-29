#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Geometry/Curve/CurveKind.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <vector>

class FrameCommandQueue;
class ProjectReadView;
class UndoStack;

// Drives clickable 3D control-point handles and an ImGuizmo translate handle for editing CurveAsset points freely in 3D space.
class CurvePointGizmoController final
{
  public:
    CurvePointGizmoController();
    virtual ~CurvePointGizmoController();

    void activate(const CADacomb::GUID& curveAssetGuid);
    void deactivate();
    bool isActive() const;

    void render(const ProjectReadView& readView, FrameCommandQueue& commandQueue, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData);

  private:
    void refresh(const ProjectReadView& readView, UndoStack& undoStack);
    void commitPoints(FrameCommandQueue& commandQueue);
    void recordUndoSizes(UndoStack& undoStack);
    bool projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;

    CADacomb::GUID          assetGuid;
    CADacomb::GUID          dragMergeGuid;
    CurveKind               curveKind = CurveKind::Spline;
    std::vector<glm::dvec3> controlPoints;
    glm::dmat4              assetTransform    = glm::dmat4(1.0);
    size_t                  selectedIndex     = 0;
    size_t                  undoCount         = 0;
    size_t                  redoCount         = 0;
    size_t                  lastStateRevision = 0;
    bool                    closed            = false;
    bool                    interpolate       = true;
    bool                    active            = false;
    bool                    needsRefresh      = false;
    bool                    dragging          = false;
};
