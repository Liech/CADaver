#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Region/Rect/AABB2.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <cstddef>
#include <glm/glm.hpp>

class FrameCommandQueue;
class ProjectReadView;
class UndoStack;

// Viewport gizmo for RectRegionAsset, providing 4 direct-drag edge handles alongside the standard transform gizmo.
class RectRegionGizmoController final
{
  public:
    RectRegionGizmoController();
    virtual ~RectRegionGizmoController();

    bool isInteracting() const;
    bool render(const ProjectReadView& readView, FrameCommandQueue& commandQueue, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData, const CADacomb::GUID& focusAssetGuid);

  private:
    void       refreshTarget(const ProjectReadView& readView, UndoStack& undoStack, const CADacomb::GUID& focusAssetGuid);
    void       commitBounds(FrameCommandQueue& commandQueue);
    void       recordUndoSizes(UndoStack& undoStack);
    glm::dvec3 getEdgeHandleLocal(size_t edgeIndex) const;
    bool       projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;
    bool       computeAxisParamFromMouse(const glm::vec2& mouseLocal, const Vulcant::Toolkit::SceneData& sceneData, double& outParam) const;

    CADacomb::GUID targetAssetGuid;
    CADacomb::GUID dragMergeGuid;
    AABB2          bounds;
    glm::dmat4     assetTransform    = glm::dmat4(1.0);
    glm::dvec3     dragAxisOrigin    = glm::dvec3(0.0);
    glm::dvec3     dragAxisDir       = glm::dvec3(1.0, 0.0, 0.0);
    double         dragStartParam    = 0.0;
    double         dragStartCoord    = 0.0;
    size_t         activeEdge        = 0;
    size_t         undoCount         = 0;
    size_t         redoCount         = 0;
    size_t         lastStateRevision = 0;
    bool           relevant          = false;
    bool           dragging          = false;
    bool           hoveringHandle    = false;
};
