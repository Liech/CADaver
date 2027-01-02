#pragma once

#include "Geometry/Triangulation/TriangulationRayPicker.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>

namespace CADacomb::CAD
{
    class ShapeIndex;
}

class CadAsset;

// Finds the closest visible B-Rep edge point and normalized curve parameter under a viewport cursor position.
class CadEditEdgePicker final
{
  public:
    CadEditEdgePicker();
    virtual ~CadEditEdgePicker();

    bool pickEdgePoint(const glm::vec2&                   mousePos,
                       const CadAsset&                    cadAsset,
                       const CADacomb::CAD::ShapeIndex&   shapeIndex,
                       const Vulcant::Toolkit::SceneData& sceneData,
                       long&                              outEdgeId,
                       double&                            outNormalizedParam,
                       glm::dvec3&                        outWorldPoint) const;

  private:
    TriangulationRayPicker triangulationPicker;
};
