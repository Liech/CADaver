#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <cstddef>
#include <glm/glm.hpp>

class FrameCommandQueue;
class ProjectReadView;
class UndoStack;

// Pure 3D viewport gizmo for BoxRegionAsset, shown in Move mode with 6 direct-drag face handles alongside the standard transform gizmo.
class BoxRegionGizmoController final
{
  public:
    BoxRegionGizmoController();
    virtual ~BoxRegionGizmoController();

    bool isInteracting() const;
    bool render(const ProjectReadView& readView, FrameCommandQueue& commandQueue, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData, const CADacomb::GUID& focusAssetGuid);

  private:
    void       refreshTarget(const ProjectReadView& readView, UndoStack& undoStack, const CADacomb::GUID& focusAssetGuid);
    void       commitBounds(FrameCommandQueue& commandQueue);
    void       recordUndoSizes(UndoStack& undoStack);
    glm::dvec3 getFaceHandleLocal(size_t faceIndex) const;
    bool       projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;
    bool       computeAxisParamFromMouse(const glm::vec2& mouseLocal, const Vulcant::Toolkit::SceneData& sceneData, double& outParam) const;

    CADacomb::GUID  targetAssetGuid;
    CADacomb::GUID  dragMergeGuid;
    CADacomb::AABB3 bounds;
    glm::dmat4      assetTransform    = glm::dmat4(1.0);
    glm::dvec3      dragAxisOrigin    = glm::dvec3(0.0);
    glm::dvec3      dragAxisDir       = glm::dvec3(1.0, 0.0, 0.0);
    double          dragStartParam    = 0.0;
    double          dragStartCoord    = 0.0;
    size_t          activeFace        = 0;
    size_t          undoCount         = 0;
    size_t          redoCount         = 0;
    size_t          lastStateRevision = 0;
    bool            relevant          = false;
    bool            dragging          = false;
    bool            hoveringHandle    = false;
};
