#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Geometry/Curve/CurveKind.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <memory>
#include <string>

class AssetContextMenuRenderer;
class AssetGizmoController;
class AssetPicker;
class BoxRegionGizmoController;
class CadEditController;
class RectRegionGizmoController;
class CadExtrudeGizmoController;
class CadExtrudePreviewState;
class CameraController;
class CurveDrawController;
class CurvePointGizmoController;
class CurvePortGizmoController;
class Defer;
class FrameCommandQueue;
class GatedDatabase;
class SelectionRectOverlay;
class UIElementFactory;
class UndoStack;
class Windows;

// Handles 3D viewport mouse picking, selection updates, and viewport asset context menus via commands.
class ViewportPickingController final
{
  public:
    ViewportPickingController();
    virtual ~ViewportPickingController();

    void startCurveDraw(CurveKind kind);
    void registerUIElements(UIElementFactory& factory, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows);

    void update(GatedDatabase&                     gatedDatabase,
                FrameCommandQueue&                 commandQueue,
                Defer&                             defer,
                UndoStack&                         undoStack,
                Windows&                           windows,
                CameraController&                  cameraController,
                const Vulcant::Toolkit::SceneData& sceneData,
                CadExtrudePreviewState&            cadExtrudePreviewState);

  private:
    void computePickPixelScale(const glm::vec2& screenPos, const Vulcant::Toolkit::SceneData& sceneData, double& outAtOrigin, double& outSlope) const;

    std::unique_ptr<AssetContextMenuRenderer>  contextMenuRenderer;
    std::unique_ptr<AssetPicker>               assetPicker;
    std::unique_ptr<AssetGizmoController>      gizmoController;
    std::unique_ptr<BoxRegionGizmoController>  boxRegionGizmoController;
    std::unique_ptr<RectRegionGizmoController> rectRegionGizmoController;
    std::unique_ptr<CadEditController>         cadEditController;
    std::unique_ptr<CadExtrudeGizmoController> extrudeGizmoController;
    std::unique_ptr<CurveDrawController>       curveDrawController;
    std::unique_ptr<CurvePointGizmoController> curvePointGizmoController;
    std::unique_ptr<CurvePortGizmoController>  curvePortGizmoController;
    std::unique_ptr<SelectionRectOverlay>      rectOverlay;
    CADacomb::GUID                             contextMenuGuid;
    CADacomb::GUID                             contextMenuRegionGuid;
    std::string                                contextMenuType;
    glm::dvec3                                 contextMenuHitPoint = glm::dvec3(0.0);
    glm::vec2                                  rectDragStart       = glm::vec2(0.0f);
    bool                                       rectDragActive      = false;
};
