#include "UI/Gizmo/RectRegionGizmoController.h"

#include "CADacomb/Core/Util/Ray.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/ProjectReadView.h"
#include "Region/Rect/RectRegionAsset.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <imgui.h>
#include <nlohmann/json.hpp>

RectRegionGizmoController::RectRegionGizmoController()
  : bounds(glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0))
{
}

RectRegionGizmoController::~RectRegionGizmoController() {}

bool RectRegionGizmoController::isInteracting() const
{
    return dragging || hoveringHandle;
}

void RectRegionGizmoController::recordUndoSizes(UndoStack& undoStack)
{
    undoCount = undoStack.getUndoHistory().size();
    redoCount = undoStack.getRedoHistory().size();
}

void RectRegionGizmoController::refreshTarget(const ProjectReadView& readView, UndoStack& undoStack, const CADacomb::GUID& focusAssetGuid)
{
    targetAssetGuid   = focusAssetGuid;
    lastStateRevision = readView.getStateRevision();
    relevant          = false;

    const auto* rectAsset = dynamic_cast<const RectRegionAsset*>(readView.tryGetAsset(focusAssetGuid));
    if (!rectAsset)
    {
        return;
    }

    bounds         = rectAsset->getBounds();
    assetTransform = rectAsset->getWorldTransform();
    relevant       = true;
    recordUndoSizes(undoStack);
}

void RectRegionGizmoController::commitBounds(FrameCommandQueue& commandQueue)
{
    const glm::dvec2& minPt   = bounds.getMin();
    const glm::dvec2& maxPt   = bounds.getMax();
    nlohmann::json    cmdJson = {
        {      "type",         "UpdateRectRegion" },
        {   "version",                          1 },
        { "assetGuid", targetAssetGuid.toString() },
        {       "min",       { minPt.x, minPt.y } },
        {       "max",       { maxPt.x, maxPt.y } },
        { "mergeGuid",   dragMergeGuid.toString() }
    };

    commandQueue.enqueue(Polyglot::Node(cmdJson));
}

glm::dvec3 RectRegionGizmoController::getEdgeHandleLocal(size_t edgeIndex) const
{
    glm::dvec2        center = bounds.getCenter();
    const glm::dvec2& minPt  = bounds.getMin();
    const glm::dvec2& maxPt  = bounds.getMax();

    switch (edgeIndex)
    {
        case 0:
            return glm::dvec3(minPt.x, center.y, 0.0);
        case 1:
            return glm::dvec3(maxPt.x, center.y, 0.0);
        case 2:
            return glm::dvec3(center.x, minPt.y, 0.0);
        case 3:
        default:
            return glm::dvec3(center.x, maxPt.y, 0.0);
    }
}

bool RectRegionGizmoController::projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const
{
    glm::dvec4 clip = glm::dmat4(sceneData.projectionMatrix) * glm::dmat4(sceneData.viewMatrix) * glm::dvec4(worldPt, 1.0);
    if (std::abs(clip.w) < 1e-9 || clip.w < 0.0)
    {
        return false;
    }
    glm::dvec3 ndc = glm::dvec3(clip) / clip.w;
    outScreen.x    = viewportOrigin.x + static_cast<float>((ndc.x * 0.5 + 0.5) * static_cast<double>(sceneData.resolution.x));
    outScreen.y    = viewportOrigin.y + static_cast<float>((ndc.y * 0.5 + 0.5) * static_cast<double>(sceneData.resolution.y));
    return true;
}

bool RectRegionGizmoController::computeAxisParamFromMouse(const glm::vec2& mouseLocal, const Vulcant::Toolkit::SceneData& sceneData, double& outParam) const
{
    CADacomb::Ray ray = CADacomb::Ray::fromScreen(mouseLocal, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
    glm::dvec3    u   = ray.getDirection();
    glm::dvec3    v   = dragAxisDir;
    glm::dvec3    w   = ray.getOrigin() - dragAxisOrigin;

    double a     = glm::dot(u, u);
    double b     = glm::dot(u, v);
    double c     = glm::dot(v, v);
    double d     = glm::dot(u, w);
    double e     = glm::dot(v, w);
    double denom = a * c - b * b;
    if (std::abs(denom) < 1e-12)
    {
        return false;
    }

    outParam = (a * e - b * d) / denom;
    return true;
}

bool RectRegionGizmoController::render(const ProjectReadView&             readView,
                                       FrameCommandQueue&                 commandQueue,
                                       UndoStack&                         undoStack,
                                       const Vulcant::Toolkit::SceneData& sceneData,
                                       const CADacomb::GUID&              focusAssetGuid)
{
    hoveringHandle = false;
    bool modified  = false;

    if (focusAssetGuid.isEmpty())
    {
        relevant        = false;
        dragging        = false;
        targetAssetGuid = CADacomb::GUID();
        return false;
    }

    if (!dragging &&
        (focusAssetGuid != targetAssetGuid || readView.getStateRevision() != lastStateRevision || undoStack.getUndoHistory().size() != undoCount || undoStack.getRedoHistory().size() != redoCount))
    {
        refreshTarget(readView, undoStack, focusAssetGuid);
    }

    if (!relevant)
    {
        return false;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    glm::vec2            viewportOrigin(viewport->Pos.x, viewport->Pos.y);
    ImDrawList*          drawList = ImGui::GetBackgroundDrawList();
    ImGuiIO&             io       = ImGui::GetIO();
    glm::vec2            mouseScreen(io.MousePos.x, io.MousePos.y);
    glm::vec2            mouseLocal = mouseScreen - viewportOrigin;

    std::array<glm::vec2, 4> screenPts{};
    std::array<bool, 4>      visiblePts{};
    for (size_t i = 0; i < 4; i++)
    {
        glm::dvec3 worldPt = glm::dvec3(assetTransform * glm::dvec4(getEdgeHandleLocal(i), 1.0));
        visiblePts[i]      = projectToScreen(worldPt, sceneData, viewportOrigin, screenPts[i]);
    }

    int hoveredEdge = -1;
    if (!io.WantCaptureMouse && !dragging)
    {
        float bestDistSq = 12.0f * 12.0f;
        for (size_t i = 0; i < 4; i++)
        {
            if (!visiblePts[i])
            {
                continue;
            }
            glm::vec2 diff = mouseScreen - screenPts[i];
            float     d2   = diff.x * diff.x + diff.y * diff.y;
            if (d2 < bestDistSq)
            {
                bestDistSq  = d2;
                hoveredEdge = static_cast<int>(i);
            }
        }
    }

    hoveringHandle = (hoveredEdge >= 0);

    if (hoveredEdge >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        activeEdge              = static_cast<size_t>(hoveredEdge);
        int        axisIdx      = static_cast<int>(activeEdge / 2);
        glm::dvec3 localHandle  = getEdgeHandleLocal(activeEdge);
        glm::dvec3 localAxisVec = glm::dvec3(0.0);
        localAxisVec[axisIdx]   = 1.0;

        dragAxisOrigin = glm::dvec3(assetTransform * glm::dvec4(localHandle, 1.0));
        dragAxisDir    = glm::dvec3(assetTransform * glm::dvec4(localAxisVec, 0.0));
        dragStartCoord = (activeEdge % 2 == 0) ? bounds.getMin()[axisIdx] : bounds.getMax()[axisIdx];

        if (glm::dot(dragAxisDir, dragAxisDir) > 1e-12 && computeAxisParamFromMouse(mouseLocal, sceneData, dragStartParam))
        {
            dragging      = true;
            dragMergeGuid = CADacomb::GUID::random();
        }
    }

    if (dragging)
    {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            double currentParam = 0.0;
            if (computeAxisParamFromMouse(mouseLocal, sceneData, currentParam))
            {
                double delta = currentParam - dragStartParam;
                if (io.KeyCtrl)
                {
                    delta = std::round(delta / 0.5) * 0.5;
                }

                int          axisIdx  = static_cast<int>(activeEdge / 2);
                double       newCoord = dragStartCoord + delta;
                glm::dvec2   minPt    = bounds.getMin();
                glm::dvec2   maxPt    = bounds.getMax();
                const double minGap   = 0.01;

                if (activeEdge % 2 == 0)
                {
                    newCoord       = std::min(newCoord, maxPt[axisIdx] - minGap);
                    minPt[axisIdx] = newCoord;
                }
                else
                {
                    newCoord       = std::max(newCoord, minPt[axisIdx] + minGap);
                    maxPt[axisIdx] = newCoord;
                }

                if (glm::length(minPt - bounds.getMin()) > 1e-6 || glm::length(maxPt - bounds.getMax()) > 1e-6)
                {
                    bounds = AABB2(minPt, maxPt);
                    commitBounds(commandQueue);
                    modified = true;

                    for (size_t i = 0; i < 4; i++)
                    {
                        glm::dvec3 worldPt = glm::dvec3(assetTransform * glm::dvec4(getEdgeHandleLocal(i), 1.0));
                        visiblePts[i]      = projectToScreen(worldPt, sceneData, viewportOrigin, screenPts[i]);
                    }
                }
            }
        }
        else
        {
            dragging = false;
        }
    }

    static const std::array<ImU32, 2> axisColors = { IM_COL32(235, 85, 85, 235), IM_COL32(95, 215, 105, 235) };
    ImU32                             border     = IM_COL32(15, 20, 28, 255);

    for (size_t i = 0; i < 4; i++)
    {
        if (!visiblePts[i])
        {
            continue;
        }
        bool  isHot  = (dragging && i == activeEdge) || (!dragging && static_cast<int>(i) == hoveredEdge);
        ImU32 fill   = isHot ? IM_COL32(255, 196, 40, 255) : axisColors[i / 2];
        float radius = isHot ? 7.5f : 5.5f;
        drawList->AddCircleFilled(ImVec2(screenPts[i].x, screenPts[i].y), radius, fill, 16);
        drawList->AddCircle(ImVec2(screenPts[i].x, screenPts[i].y), radius, border, 16, 1.5f);
    }

    return modified;
}
