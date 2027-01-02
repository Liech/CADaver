#include "UI/Cad/CadEditController.h"

#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Workspace/Selection.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Cad/CadFaceSubObjectSelection.h"
#include "Geometry/Cad/CadVertexSubObjectSelection.h"
#include "UI/Gizmo/CadExtrudeGizmoController.h"
#include "Workspace/Selection/SelectionEntry.h"

#include <imgui.h>

#include <cmath>
#include <cstdint>
#include <set>

CadEditController::CadEditController() {}

CadEditController::~CadEditController() {}

void CadEditController::activate(const CADacomb::GUID& cadAssetGuid)
{
    if (cadAssetGuid.isEmpty())
    {
        return;
    }

    if (assetGuid != cadAssetGuid)
    {
        lastShapeRevision = std::numeric_limits<size_t>::max();
    }

    assetGuid        = cadAssetGuid;
    active           = true;
    placePointActive = false;
}

void CadEditController::deactivate()
{
    active           = false;
    placePointActive = false;
    assetGuid        = CADacomb::GUID();
}

bool CadEditController::isActive() const
{
    return active;
}

bool CadEditController::isConsumingLeftClick() const
{
    return active && placePointActive;
}

void CadEditController::render(const ProjectReadView&             readView,
                               FrameCommandQueue&                 commandQueue,
                               Selection&                         selection,
                               CadExtrudeGizmoController&         extrudeGizmoController,
                               const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!active)
    {
        return;
    }

    const auto* cadAsset = dynamic_cast<const CadAsset*>(readView.tryGetAsset(assetGuid));
    if (!cadAsset)
    {
        deactivate();
        return;
    }

    if (cadAsset->getRevision() != lastShapeRevision)
    {
        cachedShapeIndex.build(cadAsset->getCadShape());
        lastShapeRevision = cadAsset->getRevision();
    }

    std::set<long> selectedVertexIds;
    std::set<long> selectedFaceIds;
    if (const SelectionEntry* entry = selection.findEntry(assetGuid))
    {
        for (const auto& subObj : entry->getSubObjects())
        {
            if (const auto* vertexSub = dynamic_cast<const CadVertexSubObjectSelection*>(subObj.get()))
            {
                std::set<long> ids = vertexSub->getIds();
                selectedVertexIds.insert(ids.begin(), ids.end());
            }
            else if (const auto* faceSub = dynamic_cast<const CadFaceSubObjectSelection*>(subObj.get()))
            {
                std::set<long> ids = faceSub->getIds();
                selectedFaceIds.insert(ids.begin(), ids.end());
            }
        }
    }

    CadEditOverlayAction action = overlay.render(placePointActive, selectedVertexIds.size(), selectedFaceIds.size());
    if (action == CadEditOverlayAction::TogglePlacePoint)
    {
        placePointActive = !placePointActive;
    }
    else if (action == CadEditOverlayAction::ConnectVertices && selectedVertexIds.size() == 2)
    {
        auto it        = selectedVertexIds.begin();
        long vertexIdA = *it;
        it++;
        long vertexIdB = *it;
        commandQueue.enqueue({
          {      "type",                  "SplitCadFace" },
          {   "version",                               1 },
          { "assetGuid",            assetGuid.toString() },
          {    "faceId",                               0 },
          { "vertexIdA", static_cast<int64_t>(vertexIdA) },
          { "vertexIdB", static_cast<int64_t>(vertexIdB) }
        });
    }
    else if (action == CadEditOverlayAction::ExtrudeFaces && !selectedFaceIds.empty())
    {
        placePointActive = false;
        extrudeGizmoController.activate(assetGuid, selectedFaceIds);
    }
    else if (action == CadEditOverlayAction::Close)
    {
        deactivate();
        return;
    }

    if (placePointActive && !ImGui::GetIO().WantCaptureMouse)
    {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        glm::vec2            mousePos(ImGui::GetIO().MousePos.x - viewport->Pos.x, ImGui::GetIO().MousePos.y - viewport->Pos.y);

        long       hoveredEdgeId = 0;
        double     hoveredParam  = 0.5;
        glm::dvec3 hoveredWorldPt(0.0);
        if (edgePicker.pickEdgePoint(mousePos, *cadAsset, cachedShapeIndex, sceneData, hoveredEdgeId, hoveredParam, hoveredWorldPt))
        {
            glm::vec2 screenPt(0.0f);
            if (projectToScreen(hoveredWorldPt, sceneData, glm::vec2(viewport->Pos.x, viewport->Pos.y), screenPt))
            {
                ImDrawList* drawList = ImGui::GetBackgroundDrawList();
                drawList->AddCircleFilled(ImVec2(screenPt.x, screenPt.y), 6.0f, IM_COL32(255, 200, 20, 255));
                drawList->AddCircle(ImVec2(screenPt.x, screenPt.y), 6.5f, IM_COL32(20, 20, 24, 255), 0, 1.5f);
            }

            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                commandQueue.enqueue({
                  {      "type",                      "SplitCadEdge" },
                  {   "version",                                   1 },
                  { "assetGuid",                assetGuid.toString() },
                  {    "edgeId", static_cast<int64_t>(hoveredEdgeId) },
                  { "parameter",                        hoveredParam }
                });
            }
        }
    }
}

bool CadEditController::projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const
{
    glm::dvec4 clip = glm::dmat4(sceneData.projectionMatrix) * glm::dmat4(sceneData.viewMatrix) * glm::dvec4(worldPt, 1.0);
    if (std::abs(clip.w) < 1e-6 || clip.w <= 0.0)
    {
        return false;
    }

    glm::dvec3 ndc = glm::dvec3(clip) / clip.w;
    outScreen.x    = viewportOrigin.x + static_cast<float>((ndc.x + 1.0) * 0.5) * sceneData.resolution.x;
    outScreen.y    = viewportOrigin.y + static_cast<float>((ndc.y + 1.0) * 0.5) * sceneData.resolution.y;
    return true;
}
