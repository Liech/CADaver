#pragma once

#include "CADacomb/CAD/Curve/SplineSampler.h"
#include "CADacomb/Util/GUID.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <vector>

class GatedDatabase;
class UndoStack;

// Pure 3D viewport gizmo for assets attached to a CurvePort, providing a draggable curve-slide handle and tangent twist ring without any overlay window.
class CurvePortGizmoController
{
  public:
    CurvePortGizmoController();
    virtual ~CurvePortGizmoController();

    bool isInteracting() const;
    void render(GatedDatabase& gatedDatabase, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData);

  private:
    void   refreshSelection(GatedDatabase& gatedDatabase, UndoStack& undoStack);
    void   rebuildWorldCurveSamples();
    void   commitCurveParameters(GatedDatabase& gatedDatabase, UndoStack& undoStack, double progress, double twistRadians);
    bool   projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;
    double findClosestScreenCurveProgress(const glm::vec2& mousePos, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin) const;
    void   recordUndoSizes(UndoStack& undoStack);

    CADacomb::GUID               selectedAssetGuid;
    CADacomb::GUID               attachmentGuid;
    CADacomb::GUID               dragMergeGuid;
    CADacomb::CAD::SplineSampler sampler;
    std::vector<glm::dvec3>      curveSampledWorldPoints;
    std::vector<double>          curveSampledArcLengths;
    double                       curveTotalLength       = 0.0;
    double                       curveProgress          = 0.0;
    double                       curveTwistRadians      = 0.0;
    double                       curveTwistStartRadians = 0.0;
    glm::dmat4                   parentWorldTransform   = glm::dmat4(1.0);
    glm::dmat4                   portWorldTransform     = glm::dmat4(1.0);
    glm::dmat4                   twistGizmoStart        = glm::dmat4(1.0);
    glm::dmat4                   twistGizmoCurrent      = glm::dmat4(1.0);
    size_t                       undoCount              = 0;
    size_t                       redoCount              = 0;
    bool                         relevant               = false;
    bool                         draggingSlide          = false;
    bool                         draggingTwist          = false;
    bool                         hoveringSlide          = false;
};
