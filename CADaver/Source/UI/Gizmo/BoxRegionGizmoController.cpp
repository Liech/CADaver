#include "UI/Gizmo/BoxRegionGizmoController.h"

#include "CADacomb/Core/Util/Ray.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Utility/MatrixJson.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <imgui.h>
#include <nlohmann/json.hpp>

BoxRegionGizmoController::BoxRegionGizmoController()
  : bounds(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(1.0, 1.0, 1.0))
{
}

BoxRegionGizmoController::~BoxRegionGizmoController() {}

bool BoxRegionGizmoController::isInteracting() const
{
    return dragging || hoveringHandle;
}

void BoxRegionGizmoController::recordUndoSizes(UndoStack& undoStack)
{
    undoCount = undoStack.getUndoHistory().size();
    redoCount = undoStack.getRedoHistory().size();
}

void BoxRegionGizmoController::refreshTarget(GatedDatabase& gatedDatabase, UndoStack& undoStack, const CADacomb::GUID& focusAssetGuid)
{
    targetAssetGuid   = focusAssetGuid;
    lastStateRevision = gatedDatabase.getStateRevision();
    relevant          = false;

    nlohmann::json boxRes = gatedDatabase
                              .execute({
                                {      "type",            "GetBoxRegion" },
                                {   "version",                         1 },
                                { "assetGuid", focusAssetGuid.toString() }
    })
                              .toJson();

    if (boxRes.value("type", "") != "GetBoxRegion")
    {
        return;
    }

    const nlohmann::json& minJson = boxRes.at("min");
    const nlohmann::json& maxJson = boxRes.at("max");
    bounds                        = CADacomb::AABB3(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                                    glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>()));

    Polyglot::Node transformRes = gatedDatabase.execute({
      {    "type",            "GetTransform" },
      { "version",                         1 },
      {    "node", focusAssetGuid.toString() }
    });
    if (transformRes["type"].asString() == "GetTransform")
    {
        assetTransform = MatrixJson::fromJson(transformRes["transform"].toJson());
    }
    else
    {
        assetTransform = glm::dmat4(1.0);
    }

    relevant = true;
    recordUndoSizes(undoStack);
}

void BoxRegionGizmoController::commitBounds(GatedDatabase& gatedDatabase, UndoStack& undoStack)
{
    const glm::dvec3& minPt   = bounds.getMin();
    const glm::dvec3& maxPt   = bounds.getMax();
    nlohmann::json    cmdJson = {
        {      "type",          "UpdateBoxRegion" },
        {   "version",                          1 },
        { "assetGuid", targetAssetGuid.toString() },
        {       "min", { minPt.x, minPt.y, minPt.z } },
        {       "max", { maxPt.x, maxPt.y, maxPt.z } },
        { "mergeGuid",   dragMergeGuid.toString() }
    };

    gatedDatabase.execute(Polyglot::Node(cmdJson));
    lastStateRevision = gatedDatabase.getStateRevision();
    recordUndoSizes(undoStack);
}

glm::dvec3 BoxRegionGizmoController::getFaceHandleLocal(size_t faceIndex) const
{
    glm::dvec3        center = bounds.getCenter();
    const glm::dvec3& minPt  = bounds.getMin();
    const glm::dvec3& maxPt  = bounds.getMax();

    switch (faceIndex)
    {
        case 0:
            return glm::dvec3(minPt.x, center.y, center.z);
        case 1:
            return glm::dvec3(maxPt.x, center.y, center.z);
        case 2:
            return glm::dvec3(center.x, minPt.y, center.z);
        case 3:
            return glm::dvec3(center.x, maxPt.y, center.z);
        case 4:
            return glm::dvec3(center.x, center.y, minPt.z);
        case 5:
        default:
            return glm::dvec3(center.x, center.y, maxPt.z);
    }
}

bool BoxRegionGizmoController::projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const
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

bool BoxRegionGizmoController::computeAxisParamFromMouse(const glm::vec2& mouseLocal, const Vulcant::Toolkit::SceneData& sceneData, double& outParam) const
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

bool BoxRegionGizmoController::render(GatedDatabase& gatedDatabase, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData, const CADacomb::GUID& focusAssetGuid)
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

    if (!dragging && (focusAssetGuid != targetAssetGuid || gatedDatabase.getStateRevision() != lastStateRevision || undoStack.getUndoHistory().size() != undoCount
                      || undoStack.getRedoHistory().size() != redoCount))
    {
        refreshTarget(gatedDatabase, undoStack, focusAssetGuid);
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

    std::array<glm::vec2, 6> screenPts{};
    std::array<bool, 6>      visiblePts{};
    for (size_t i = 0; i < 6; i++)
    {
        glm::dvec3 worldPt = glm::dvec3(assetTransform * glm::dvec4(getFaceHandleLocal(i), 1.0));
        visiblePts[i]      = projectToScreen(worldPt, sceneData, viewportOrigin, screenPts[i]);
    }

    int hoveredFace = -1;
    if (!io.WantCaptureMouse && !dragging)
    {
        float bestDistSq = 12.0f * 12.0f;
        for (size_t i = 0; i < 6; i++)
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
                hoveredFace = static_cast<int>(i);
            }
        }
    }

    hoveringHandle = (hoveredFace >= 0);

    if (hoveredFace >= 0 && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        activeFace               = static_cast<size_t>(hoveredFace);
        int        axisIdx       = static_cast<int>(activeFace / 2);
        glm::dvec3 localHandle   = getFaceHandleLocal(activeFace);
        glm::dvec3 localAxisVec  = glm::dvec3(0.0);
        localAxisVec[axisIdx]    = 1.0;

        dragAxisOrigin = glm::dvec3(assetTransform * glm::dvec4(localHandle, 1.0));
        dragAxisDir    = glm::dvec3(assetTransform * glm::dvec4(localAxisVec, 0.0));
        dragStartCoord = (activeFace % 2 == 0) ? bounds.getMin()[axisIdx] : bounds.getMax()[axisIdx];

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

                int          axisIdx  = static_cast<int>(activeFace / 2);
                double       newCoord = dragStartCoord + delta;
                glm::dvec3   minPt    = bounds.getMin();
                glm::dvec3   maxPt    = bounds.getMax();
                const double minGap   = 0.01;

                if (activeFace % 2 == 0)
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
                    bounds = CADacomb::AABB3(minPt, maxPt);
                    commitBounds(gatedDatabase, undoStack);
                    modified = true;

                    for (size_t i = 0; i < 6; i++)
                    {
                        glm::dvec3 worldPt = glm::dvec3(assetTransform * glm::dvec4(getFaceHandleLocal(i), 1.0));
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

    static const std::array<ImU32, 3> axisColors = { IM_COL32(235, 85, 85, 235), IM_COL32(95, 215, 105, 235), IM_COL32(90, 165, 245, 235) };
    ImU32                             border     = IM_COL32(15, 20, 28, 255);

    for (size_t i = 0; i < 6; i++)
    {
        if (!visiblePts[i])
        {
            continue;
        }
        bool  isHot  = (dragging && i == activeFace) || (!dragging && static_cast<int>(i) == hoveredFace);
        ImU32 fill   = isHot ? IM_COL32(255, 196, 40, 255) : axisColors[i / 2];
        float radius = isHot ? 7.5f : 5.5f;
        drawList->AddCircleFilled(ImVec2(screenPts[i].x, screenPts[i].y), radius, fill, 16);
        drawList->AddCircle(ImVec2(screenPts[i].x, screenPts[i].y), radius, border, 16, 1.5f);
    }

    return modified;
}
