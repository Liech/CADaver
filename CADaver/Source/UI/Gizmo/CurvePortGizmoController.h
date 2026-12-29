#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Geometry/CAD/SplineSampler.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <vector>

class FrameCommandQueue;
class ProjectReadView;
class UndoStack;

// Pure 3D viewport gizmo for assets attached to a CurvePort, shown in Move mode with a draggable curve-slide handle and 3D tangent twist ring.
class CurvePortGizmoController final
{
  public:
    CurvePortGizmoController();
    virtual ~CurvePortGizmoController();

    bool isInteracting() const;
    bool render(const ProjectReadView& readView, FrameCommandQueue& commandQueue, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData, const CADacomb::GUID& focusAssetGuid);

  private:
    void   refreshTarget(const ProjectReadView& readView, UndoStack& undoStack, const CADacomb::GUID& focusAssetGuid);
    void   rebuildWorldCurveSamples();
    void   commitCurveParameters(FrameCommandQueue& commandQueue, double progress, double twistRadians);
    bool   projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;
    double findClosestScreenCurveProgress(const glm::vec2& mousePos, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin) const;
    bool   computeTwistAngleFromMouse(const glm::vec2& mouseLocal, const Vulcant::Toolkit::SceneData& sceneData, double& outAngle) const;
    double computeRingWorldRadius(const glm::dvec3& origin, const Vulcant::Toolkit::SceneData& sceneData) const;
    void   recordUndoSizes(UndoStack& undoStack);

    CADacomb::GUID               targetAssetGuid;
    CADacomb::GUID               attachmentGuid;
    CADacomb::GUID               dragMergeGuid;
    CADacomb::CAD::SplineSampler sampler;
    std::vector<glm::dvec3>      curveSampledWorldPoints;
    std::vector<double>          curveSampledArcLengths;
    double                       curveTotalLength       = 0.0;
    double                       curveProgress          = 0.0;
    double                       curveTwistRadians      = 0.0;
    double                       curveTwistStartRadians = 0.0;
    double                       twistDragStartAngle    = 0.0;
    glm::dvec3                   twistDragOrigin        = glm::dvec3(0.0);
    glm::dvec3                   twistDragNormal        = glm::dvec3(1.0, 0.0, 0.0);
    glm::dvec3                   twistDragBinormal      = glm::dvec3(0.0, 1.0, 0.0);
    glm::dvec3                   twistDragTangent       = glm::dvec3(0.0, 0.0, 1.0);
    glm::dmat4                   parentWorldTransform   = glm::dmat4(1.0);
    glm::dmat4                   portWorldTransform     = glm::dmat4(1.0);
    size_t                       undoCount              = 0;
    size_t                       redoCount              = 0;
    size_t                       lastStateRevision      = 0;
    bool                         relevant               = false;
    bool                         draggingSlide          = false;
    bool                         draggingTwist          = false;
    bool                         hoveringHandle         = false;
};
