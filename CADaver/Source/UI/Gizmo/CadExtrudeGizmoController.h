#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "UI/Gizmo/CadExtrudeGizmoOverlay.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <set>

class CadExtrudePreviewState;
class FrameCommandQueue;

// Drives a 1-axis ImGuizmo arrow handle and live preview for interactive CAD B-Rep face extrusion.
class CadExtrudeGizmoController final
{
  public:
    CadExtrudeGizmoController();
    virtual ~CadExtrudeGizmoController();

    void activate(const CADacomb::GUID& assetGuid, const std::set<size_t>& faceIndices);
    void deactivate(CadExtrudePreviewState& previewState);
    void deactivate();
    bool isActive() const;

    void render(FrameCommandQueue& commandQueue, const Vulcant::Toolkit::SceneData& sceneData, CadExtrudePreviewState& previewState);

    static glm::dmat4 BuildExtrudeGizmoMatrix(const glm::dvec3& originWorld, const glm::dvec3& normalWorld, double distance);
    static double     ComputeDistanceFromGizmo(const glm::dmat4& gizmoMatrix, const glm::dvec3& originWorld, const glm::dvec3& normalWorld);

  private:
    void commitExtrusion(FrameCommandQueue& commandQueue);

    CadExtrudeGizmoOverlay overlay;
    CADacomb::GUID         assetGuid;
    std::set<size_t>       faceIndices;
    double                 distance = 0.0;
    bool                   active   = false;
};
