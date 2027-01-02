#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Geometry/CAD/ShapeIndex.h"
#include "UI/Cad/CadEditEdgePicker.h"
#include "UI/Cad/CadEditOverlay.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <cstddef>
#include <glm/glm.hpp>
#include <limits>

class CadExtrudeGizmoController;
class FrameCommandQueue;
class ProjectReadView;
class Selection;

// Interactive viewport controller for direct B-Rep editing tools on a CadAsset.
class CadEditController final
{
  public:
    CadEditController();
    virtual ~CadEditController();

    void activate(const CADacomb::GUID& cadAssetGuid);
    void deactivate();
    bool isActive() const;
    bool isConsumingLeftClick() const;

    void render(const ProjectReadView&             readView,
                FrameCommandQueue&                 commandQueue,
                Selection&                         selection,
                CadExtrudeGizmoController&         extrudeGizmoController,
                const Vulcant::Toolkit::SceneData& sceneData);

  private:
    bool projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const;

    CadEditOverlay            overlay;
    CadEditEdgePicker         edgePicker;
    CADacomb::CAD::ShapeIndex cachedShapeIndex;
    CADacomb::GUID            assetGuid;
    size_t                    lastShapeRevision = std::numeric_limits<size_t>::max();
    bool                      active            = false;
    bool                      placePointActive  = false;
};
