#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "UI/Gizmo/GizmoMode.h"
#include "UI/Gizmo/GizmoOverlay.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>

class FrameCommandQueue;
class ProjectReadView;
class UndoStack;

// Drives an ImGuizmo transform handle for a single asset with drag-merged undo steps.
class AssetGizmoController final
{
  public:
    AssetGizmoController();
    virtual ~AssetGizmoController();

    void                  activate(const CADacomb::GUID& assetGuid, const glm::dvec3& hitPoint, GizmoMode mode);
    void                  activate(const CADacomb::GUID& assetGuid, const CADacomb::GUID& contextRegionGuid, const glm::dvec3& hitPoint, GizmoMode mode);
    void                  deactivate();
    void                  requestRefresh();
    bool                  isActive() const;
    const CADacomb::GUID& getActiveAssetGuid() const;
    const CADacomb::GUID& getActiveTransformTargetGuid() const;
    void                  render(const ProjectReadView& readView, FrameCommandQueue& commandQueue, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData);

    static glm::dmat4 BuildGizmoMatrix(const glm::dvec3& pivot, const glm::dmat4& assetTransform, bool localSpace);
    static glm::dmat4 ComposeAssetTransform(const glm::dmat4& gizmoCurrent, const glm::dmat4& gizmoStart, const glm::dmat4& assetStart);

  private:
    void refresh(const ProjectReadView& readView, UndoStack& undoStack);
    void recordUndoSizes(UndoStack& undoStack);

    GizmoOverlay   overlay;
    CADacomb::GUID assetGuid;
    CADacomb::GUID contextRegionGuid;
    CADacomb::GUID resolvedTargetGuid;
    CADacomb::GUID parentAttachmentGuid;
    CADacomb::GUID dragMergeGuid;
    glm::dvec3     hitPointWorld            = glm::dvec3(0.0);
    glm::dvec3     localHitPoint            = glm::dvec3(0.0);
    glm::dvec3     aabbCenter               = glm::dvec3(0.0);
    glm::dmat4     assetTransform           = glm::dmat4(1.0);
    glm::dmat4     contextFrameTransform    = glm::dmat4(1.0);
    glm::dmat4     parentPortWorldTransform = glm::dmat4(1.0);
    glm::dmat4     connectionLocalOffset    = glm::dmat4(1.0);
    glm::dmat4     gizmoStart               = glm::dmat4(1.0);
    glm::dmat4     gizmoCurrent             = glm::dmat4(1.0);
    glm::dmat4     assetStart               = glm::dmat4(1.0);
    size_t         undoCount                = 0;
    size_t         redoCount                = 0;
    size_t         lastStateRevision        = 0;
    bool           active                   = false;
    bool           needsRefresh             = false;
    bool           localHitPending          = false;
    bool           dragging                 = false;
};
