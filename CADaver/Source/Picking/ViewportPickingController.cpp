#include "Picking/ViewportPickingController.h"

#include "CADacomb/Core/Util/Ray.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Camera/CameraController.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Picking/SelectionRectOverlay.h"
#include "UI/ContextMenu/AssetContextMenuRenderer.h"
#include "UI/Curve/CurveDrawController.h"
#include "UI/Curve/DrawCurveMenuEntry.h"
#include "UI/Gizmo/AssetGizmoController.h"
#include "UI/Gizmo/BoxRegionGizmoController.h"
#include "UI/Gizmo/CadExtrudeGizmoController.h"
#include "UI/Gizmo/CurvePointGizmoController.h"
#include "UI/Gizmo/CurvePortGizmoController.h"
#include "UIElement/UIElementFactory.h"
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
    extrudeGizmoController->deactivate();
    curvePointGizmoController->deactivate();
    curveDrawController->activate(kind);
}

void ViewportPickingController::registerUIElements(UIElementFactory& factory, GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
{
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

        bool curveToolActive = curveDrawController->isActive() || curvePointGizmoController->isActive() || curvePortGizmoController->isInteracting() || boxRegionGizmoController->isInteracting();
        if (!io.WantCaptureMouse && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing() && !curveToolActive)
        {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                rectDragActive = true;
                rectDragStart  = mousePos;
            }

            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                rectDragActive     = false;
                CADacomb::Ray ray  = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
                PickResult    pick = assetPicker->pickRay(ray, readView->getProject());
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
                    CADacomb::Ray ray  = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
                    PickResult    pick = assetPicker->pickRay(ray, readView->getProject());

                    if (pick.isHit())
                    {
                        contextMenuGuid     = pick.getAssetGuid();
                        contextMenuType     = pick.getAssetType();
                        contextMenuHitPoint = pick.getHitPoint();

                        if (!windows.getProjectSnapshot().isAssetSelected(contextMenuGuid))
                        {
                            nlohmann::json subObjectJson = pick.hasSubObject() ? pick.getSubObject()->toJson() : nlohmann::json(nullptr);
                            commandQueue.enqueue({
                              {       "type",              "SelectAsset" },
                              {    "version",                          1 },
                              {  "assetGuid", contextMenuGuid.toString() },
                              {       "mode",                  "Replace" },
                              { "subObjects",              subObjectJson }
                            });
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

                        glm::dmat4     vp     = glm::dmat4(sceneData.projectionMatrix) * glm::dmat4(sceneData.viewMatrix);
                        nlohmann::json vpJson = nlohmann::json::array();
                        for (int col = 0; col < 4; col++)
                        {
                            for (int row = 0; row < 4; row++)
                            {
                                vpJson.push_back(vp[col][row]);
                            }
                        }

                        std::string containmentStr = (delta.y >= 0.0f) ? "Include" : "Touch";
                        std::string visibilityStr  = (delta.x >= 0.0f) ? "XRay" : "VisibleSurface";
                        std::string modeStr        = io.KeyCtrl ? "Remove" : (io.KeyShift ? "Add" : "Replace");

                        commandQueue.enqueue(Polyglot::Node(nlohmann::json{
                          {           "type",           "SelectByRect" },
                          {        "version",                        1 },
                          { "viewProjection",                   vpJson },
                          {        "rectMin", { rectMin.x, rectMin.y } },
                          {        "rectMax", { rectMax.x, rectMax.y } },
                          {    "containment",           containmentStr },
                          {     "visibility",            visibilityStr },
                          {           "mode",                  modeStr }
                        }));
                    }
                }
                else if (!io.WantCaptureMouse && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing())
                {
                    CADacomb::Ray ray  = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
                    PickResult    pick = assetPicker->pickRay(ray, readView->getProject());

                    if (pick.isHit())
                    {
                        nlohmann::json subObjectJson = pick.hasSubObject() ? pick.getSubObject()->toJson() : nlohmann::json(nullptr);
                        commandQueue.enqueue({
                          {       "type",                                             "SelectAsset" },
                          {    "version",                                                         1 },
                          {  "assetGuid",                            pick.getAssetGuid().toString() },
                          {       "mode", io.KeyCtrl ? "Remove" : (io.KeyShift ? "Add" : "Replace") },
                          { "subObjects",                                             subObjectJson }
                        });
                    }
                    else if (!io.KeyShift && !io.KeyCtrl)
                    {
                        commandQueue.enqueue({
                          {    "type", "ClearSelection" },
                          { "version",                1 }
                        });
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
        contextMenuRenderer->renderPopup(
          gatedDatabase, windows, contextMenuGuid, contextMenuType, "ViewportAssetContextMenu", *gizmoController, *extrudeGizmoController, *curvePointGizmoController, contextMenuHitPoint);
    }

    {
        std::unique_ptr<ProjectReadView> readView         = gatedDatabase.getReadView();
        CADacomb::GUID                   activeGizmoAsset = gizmoController->isActive() ? gizmoController->getActiveAssetGuid() : CADacomb::GUID();
        if (curvePortGizmoController->render(*readView, commandQueue, undoStack, sceneData, activeGizmoAsset))
        {
            gizmoController->requestRefresh();
        }
        if (boxRegionGizmoController->render(*readView, commandQueue, undoStack, sceneData, activeGizmoAsset))
        {
            gizmoController->requestRefresh();
        }
        ImGuizmo::Enable(!curvePortGizmoController->isInteracting() && !boxRegionGizmoController->isInteracting());
        gizmoController->render(*readView, commandQueue, undoStack, sceneData);
        ImGuizmo::Enable(true);
        extrudeGizmoController->render(commandQueue, sceneData, cadExtrudePreviewState);
        curveDrawController->render(gatedDatabase, defer, sceneData);
        curvePointGizmoController->render(*readView, commandQueue, undoStack, sceneData);
    }
}
