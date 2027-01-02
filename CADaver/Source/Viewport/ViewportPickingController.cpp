#include "Viewport/ViewportPickingController.h"

#include "CADacomb/Core/Util/Ray.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "CADaverClient/Workspace/RectSelector.h"
#include "CADaverClient/Workspace/Selection.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "UI/Cad/CadEditController.h"
#include "UI/ContextMenu/AssetContextMenuRenderer.h"
#include "UI/Curve/CurveDrawController.h"
#include "UI/Curve/DrawCurveMenuEntry.h"
#include "UI/Gizmo/AssetGizmoController.h"
#include "UI/Gizmo/BoxRegionGizmoController.h"
#include "UI/Gizmo/CadExtrudeGizmoController.h"
#include "UI/Gizmo/CurvePointGizmoController.h"
#include "UI/Gizmo/CurvePortGizmoController.h"
#include "UI/Gizmo/RectRegionGizmoController.h"
#include "UIElement/UIElementFactory.h"
#include "Viewport/CameraController.h"
#include "Viewport/SelectionRectOverlay.h"
#include "Windows/Windows.h"
#include "Workspace/Selection/Picking/AssetPicker.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Workspace/Selection/Picking/RectSelectionContainment.h"
#include "Workspace/Selection/Picking/RectSelectionVisibility.h"
#include "Workspace/Selection/SubObjectSelection.h"

#include <imgui.h>

#include <ImGuizmo.h>
#include <algorithm>
#include <nlohmann/json.hpp>

ViewportPickingController::ViewportPickingController()
  : contextMenuRenderer(std::make_unique<AssetContextMenuRenderer>())
  , assetPicker(std::make_unique<AssetPicker>())
  , gizmoController(std::make_unique<AssetGizmoController>())
  , boxRegionGizmoController(std::make_unique<BoxRegionGizmoController>())
  , rectRegionGizmoController(std::make_unique<RectRegionGizmoController>())
  , cadEditController(std::make_unique<CadEditController>())
  , extrudeGizmoController(std::make_unique<CadExtrudeGizmoController>())
  , curveDrawController(std::make_unique<CurveDrawController>())
  , curvePointGizmoController(std::make_unique<CurvePointGizmoController>())
  , curvePortGizmoController(std::make_unique<CurvePortGizmoController>())
  , rectOverlay(std::make_unique<SelectionRectOverlay>())
{
}

ViewportPickingController::~ViewportPickingController() {}

void ViewportPickingController::startCurveDraw(CurveKind kind)
{
    gizmoController->deactivate();
    cadEditController->deactivate();
    extrudeGizmoController->deactivate();
    curvePointGizmoController->deactivate();
    curveDrawController->activate(kind);
}

void ViewportPickingController::registerUIElements(UIElementFactory& factory, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
{
    windows.setMoveAssetHandler(
      [this](const CADacomb::GUID& assetGuid, const CADacomb::GUID& contextRegionGuid)
      {
          extrudeGizmoController->deactivate();
          curvePointGizmoController->deactivate();
          gizmoController->activate(assetGuid, contextRegionGuid, glm::dvec3(0.0), GizmoMode::Translate);
      });
    factory.registerElement("CreateDrawCurve", [this, &gatedDatabase, &undoStack, &windows]() { return std::make_shared<DrawCurveMenuEntry>(*this, gatedDatabase, undoStack, windows); });
}

void ViewportPickingController::update(GatedDatabase&                     gatedDatabase,
                                       FrameCommandQueue&                 commandQueue,
                                       Defer&                             defer,
                                       UndoStack&                         undoStack,
                                       Windows&                           windows,
                                       CameraController&                  cameraController,
                                       const Vulcant::Toolkit::SceneData& sceneData,
                                       CadExtrudePreviewState&            cadExtrudePreviewState)
{
    const float          dragThreshold = 4.0f;
    ImGuiIO&             io            = ImGui::GetIO();
    const ImGuiViewport* viewport      = ImGui::GetMainViewport();
    glm::vec2            mousePos(io.MousePos.x - viewport->Pos.x, io.MousePos.y - viewport->Pos.y);

    {
        std::unique_ptr<ProjectReadView> readView = gatedDatabase.getReadView();

        bool curveToolActive = curveDrawController->isActive() || curvePointGizmoController->isActive() || curvePortGizmoController->isInteracting() || boxRegionGizmoController->isInteracting() ||
                               rectRegionGizmoController->isInteracting() || cadEditController->isConsumingLeftClick();
        if (!io.WantCaptureMouse && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing() && !curveToolActive)
        {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                rectDragActive = true;
                rectDragStart  = mousePos;
            }

            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                rectDragActive                  = false;
                CADacomb::Ray ray               = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
                double        pixelSizeAtOrigin = 0.0;
                double        pixelSizeSlope    = 0.0;
                computePickPixelScale(mousePos, sceneData, pixelSizeAtOrigin, pixelSizeSlope);
                PickResult pick = assetPicker->pickRay(ray, readView->getProject(), pixelSizeAtOrigin, pixelSizeSlope);
                if (pick.isHit())
                {
                    cameraController.setFocusPoint(pick.getHitPoint());
                }
            }

            if (ImGui::IsMouseReleased(ImGuiMouseButton_Right))
            {
                ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Right, 0.0f);
                if (delta.x * delta.x + delta.y * delta.y <= dragThreshold * dragThreshold)
                {
                    CADacomb::Ray ray               = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
                    double        pixelSizeAtOrigin = 0.0;
                    double        pixelSizeSlope    = 0.0;
                    computePickPixelScale(mousePos, sceneData, pixelSizeAtOrigin, pixelSizeSlope);
                    PickResult pick = assetPicker->pickRay(ray, readView->getProject(), pixelSizeAtOrigin, pixelSizeSlope);

                    if (pick.isHit())
                    {
                        contextMenuGuid       = pick.getAssetGuid();
                        contextMenuRegionGuid = pick.getContextRegionGuid();
                        contextMenuType       = pick.getAssetType();
                        contextMenuHitPoint   = pick.getHitPoint();

                        Selection& selection = windows.getWorkspace()->getSelection();
                        if (!selection.isSelected(contextMenuGuid, contextMenuRegionGuid))
                        {
                            SelectionEntry entry;
                            entry.setTargetGuid(contextMenuGuid);
                            entry.setContextRegionGuid(contextMenuRegionGuid);
                            if (pick.hasSubObject())
                            {
                                entry.addSubObject(pick.getSubObject()->clone());
                            }
                            selection.select(entry);
                        }

                        ImGui::OpenPopup("ViewportAssetContextMenu");
                    }
                }
            }
        }

        if (rectDragActive)
        {
            glm::vec2 delta  = mousePos - rectDragStart;
            bool      isDrag = (delta.x * delta.x + delta.y * delta.y) > (dragThreshold * dragThreshold);

            if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                if (isDrag)
                {
                    RectSelectionContainment containment = (delta.y >= 0.0f) ? RectSelectionContainment::Include : RectSelectionContainment::Touch;
                    RectSelectionVisibility  visibility  = (delta.x >= 0.0f) ? RectSelectionVisibility::XRay : RectSelectionVisibility::VisibleSurface;
                    rectOverlay->render(rectDragStart, mousePos, glm::vec2(viewport->Pos.x, viewport->Pos.y), containment, visibility);
                }
            }
            else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
            {
                rectDragActive = false;

                if (isDrag)
                {
                    if (sceneData.resolution.x > 0.0f && sceneData.resolution.y > 0.0f)
                    {
                        glm::dvec2 ndcStart((2.0 * static_cast<double>(rectDragStart.x)) / static_cast<double>(sceneData.resolution.x) - 1.0,
                                            (2.0 * static_cast<double>(rectDragStart.y)) / static_cast<double>(sceneData.resolution.y) - 1.0);
                        glm::dvec2 ndcEnd((2.0 * static_cast<double>(mousePos.x)) / static_cast<double>(sceneData.resolution.x) - 1.0,
                                          (2.0 * static_cast<double>(mousePos.y)) / static_cast<double>(sceneData.resolution.y) - 1.0);
                        glm::dvec2 rectMin(std::min(ndcStart.x, ndcEnd.x), std::min(ndcStart.y, ndcEnd.y));
                        glm::dvec2 rectMax(std::max(ndcStart.x, ndcEnd.x), std::max(ndcStart.y, ndcEnd.y));

                        glm::dmat4               vp          = glm::dmat4(sceneData.projectionMatrix) * glm::dmat4(sceneData.viewMatrix);
                        RectSelectionContainment containment = (delta.y >= 0.0f) ? RectSelectionContainment::Include : RectSelectionContainment::Touch;
                        RectSelectionVisibility  visibility  = (delta.x >= 0.0f) ? RectSelectionVisibility::XRay : RectSelectionVisibility::VisibleSurface;
                        SelectionMode            mode        = io.KeyCtrl ? SelectionMode::Remove : (io.KeyShift ? SelectionMode::Add : SelectionMode::Replace);

                        RectSelector rectSelector;
                        rectSelector.select(vp, rectMin, rectMax, readView->getProject(), containment, visibility, mode, windows.getWorkspace()->getSelection());
                    }
                }
                else if (!io.WantCaptureMouse && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing())
                {
                    CADacomb::Ray ray               = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
                    double        pixelSizeAtOrigin = 0.0;
                    double        pixelSizeSlope    = 0.0;
                    computePickPixelScale(mousePos, sceneData, pixelSizeAtOrigin, pixelSizeSlope);
                    PickResult pick = assetPicker->pickRay(ray, readView->getProject(), pixelSizeAtOrigin, pixelSizeSlope);

                    Selection& selection = windows.getWorkspace()->getSelection();
                    if (pick.isHit())
                    {
                        SelectionEntry entry;
                        entry.setTargetGuid(pick.getAssetGuid());
                        entry.setContextRegionGuid(pick.getContextRegionGuid());
                        if (pick.hasSubObject())
                        {
                            entry.addSubObject(pick.getSubObject()->clone());
                        }
                        SelectionMode mode = io.KeyCtrl ? SelectionMode::Remove : (io.KeyShift ? SelectionMode::Add : SelectionMode::Replace);
                        selection.apply(entry, mode);
                    }
                    else if (!io.KeyShift && !io.KeyCtrl)
                    {
                        selection.clear();
                    }
                }
            }
            else
            {
                rectDragActive = false;
            }
        }
    }

    if (!contextMenuGuid.isEmpty())
    {
        contextMenuRenderer->renderPopup(gatedDatabase,
                                         windows,
                                         contextMenuGuid,
                                         contextMenuRegionGuid,
                                         contextMenuType,
                                         "ViewportAssetContextMenu",
                                         *gizmoController,
                                         *cadEditController,
                                         *extrudeGizmoController,
                                         *curvePointGizmoController,
                                         contextMenuHitPoint);
    }

    {
        std::unique_ptr<ProjectReadView> readView          = gatedDatabase.getReadView();
        CADacomb::GUID                   activeGizmoAsset  = gizmoController->isActive() ? gizmoController->getActiveAssetGuid() : CADacomb::GUID();
        CADacomb::GUID                   activeGizmoTarget = gizmoController->isActive() ? gizmoController->getActiveTransformTargetGuid() : CADacomb::GUID();
        if (curvePortGizmoController->render(*readView, commandQueue, undoStack, sceneData, activeGizmoAsset))
        {
            gizmoController->requestRefresh();
        }
        if (boxRegionGizmoController->render(*readView, commandQueue, undoStack, sceneData, activeGizmoTarget))
        {
            gizmoController->requestRefresh();
        }
        if (rectRegionGizmoController->render(*readView, commandQueue, undoStack, sceneData, activeGizmoTarget))
        {
            gizmoController->requestRefresh();
        }
        ImGuizmo::Enable(!curvePortGizmoController->isInteracting() && !boxRegionGizmoController->isInteracting() && !rectRegionGizmoController->isInteracting());
        gizmoController->render(*readView, commandQueue, undoStack, sceneData);
        ImGuizmo::Enable(true);
        extrudeGizmoController->render(commandQueue, sceneData, cadExtrudePreviewState);
        cadEditController->render(*readView, commandQueue, windows.getWorkspace()->getSelection(), *extrudeGizmoController, sceneData);
        curveDrawController->render(commandQueue, *windows.getWorkspace(), sceneData);
        curvePointGizmoController->render(*readView, commandQueue, undoStack, sceneData);
    }
}

void ViewportPickingController::computePickPixelScale(const glm::vec2& screenPos, const Vulcant::Toolkit::SceneData& sceneData, double& outAtOrigin, double& outSlope) const
{
    outAtOrigin = 0.0;
    outSlope    = 0.0;

    if (sceneData.resolution.x <= 0.0f || sceneData.resolution.y <= 0.0f)
    {
        return;
    }

    double ndcX     = (2.0 * static_cast<double>(screenPos.x)) / static_cast<double>(sceneData.resolution.x) - 1.0;
    double ndcY     = (2.0 * static_cast<double>(screenPos.y)) / static_cast<double>(sceneData.resolution.y) - 1.0;
    double ndcXNext = (2.0 * static_cast<double>(screenPos.x + 1.0f)) / static_cast<double>(sceneData.resolution.x) - 1.0;

    glm::dmat4 invViewProj = glm::dmat4(sceneData.invViewMatrix) * glm::dmat4(sceneData.invProjectionMatrix);

    glm::dvec4 near0H = invViewProj * glm::dvec4(ndcX, ndcY, -1.0, 1.0);
    glm::dvec4 mid0H  = invViewProj * glm::dvec4(ndcX, ndcY, 0.0, 1.0);
    glm::dvec4 near1H = invViewProj * glm::dvec4(ndcXNext, ndcY, -1.0, 1.0);
    glm::dvec4 mid1H  = invViewProj * glm::dvec4(ndcXNext, ndcY, 0.0, 1.0);

    if (glm::abs(near0H.w) < 1e-12 || glm::abs(mid0H.w) < 1e-12 || glm::abs(near1H.w) < 1e-12 || glm::abs(mid1H.w) < 1e-12)
    {
        return;
    }

    glm::dvec3 near0 = glm::dvec3(near0H) / near0H.w;
    glm::dvec3 mid0  = glm::dvec3(mid0H) / mid0H.w;
    glm::dvec3 near1 = glm::dvec3(near1H) / near1H.w;
    glm::dvec3 mid1  = glm::dvec3(mid1H) / mid1H.w;

    outAtOrigin    = glm::length(near1 - near0);
    double midDist = glm::length(mid0 - near0);
    double atMid   = glm::length(mid1 - mid0);
    outSlope       = (midDist > 1e-12) ? std::max((atMid - outAtOrigin) / midDist, 0.0) : 0.0;
}
