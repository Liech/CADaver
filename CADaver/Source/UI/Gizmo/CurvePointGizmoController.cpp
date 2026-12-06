#include "UI/Gizmo/CurvePointGizmoController.h"

#include "Database/Asset/Geometry/CurveAsset.h"
#include "Execution/GatedDatabase.h"
#include "Execution/UndoStack.h"
#include "Utility/MatrixJson.h"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <ImGuizmo.h>
#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

CurvePointGizmoController::CurvePointGizmoController() {}

CurvePointGizmoController::~CurvePointGizmoController() {}

void CurvePointGizmoController::activate(const CADacomb::GUID& curveAssetGuid)
{
    if (curveAssetGuid.isEmpty())
    {
        return;
    }

    assetGuid     = curveAssetGuid;
    dragMergeGuid = CADacomb::GUID::random();
    selectedIndex = 0;
    active        = true;
    needsRefresh  = true;
    dragging      = false;
}

void CurvePointGizmoController::deactivate()
{
    active   = false;
    dragging = false;
    controlPoints.clear();
}

bool CurvePointGizmoController::isActive() const
{
    return active;
}

void CurvePointGizmoController::recordUndoSizes(UndoStack& undoStack)
{
    undoCount = undoStack.getUndoHistory().size();
    redoCount = undoStack.getRedoHistory().size();
}

void CurvePointGizmoController::refresh(GatedDatabase& gatedDatabase, UndoStack& undoStack)
{
    nlohmann::json curveRes = gatedDatabase
                                .execute({
                                  {      "type",      "GetCurveAsset" },
                                  {   "version",                    1 },
                                  { "assetGuid", assetGuid.toString() }
    })
                                .toJson();

    if (curveRes.value("type", "") != "GetCurveAsset")
    {
        deactivate();
        return;
    }

    curveKind   = CurveAsset::KindFromString(curveRes.at("curveKind").get<std::string>());
    closed      = curveRes.at("closed").get<bool>();
    interpolate = curveRes.at("interpolate").get<bool>();
    controlPoints.clear();
    for (const auto& ptJson : curveRes.at("controlPoints"))
    {
        controlPoints.emplace_back(ptJson.at(0).get<double>(), ptJson.at(1).get<double>(), ptJson.at(2).get<double>());
    }

    if (controlPoints.empty())
    {
        deactivate();
        return;
    }

    if (selectedIndex >= controlPoints.size())
    {
        selectedIndex = controlPoints.size() - 1;
    }

    Polyglot::Node transformRes = gatedDatabase.execute({
      {    "type",       "GetTransform" },
      { "version",                    1 },
      {    "node", assetGuid.toString() }
    });
    if (transformRes["type"].asString() == "GetTransform")
    {
        assetTransform = MatrixJson::fromJson(transformRes["transform"].toJson());
    }
    else
    {
        assetTransform = glm::dmat4(1.0);
    }

    needsRefresh = false;
    recordUndoSizes(undoStack);
}

void CurvePointGizmoController::commitPoints(GatedDatabase& gatedDatabase, UndoStack& undoStack, bool includeFlags)
{
    nlohmann::json ptsJson = nlohmann::json::array();
    for (const glm::dvec3& pt : controlPoints)
    {
        ptsJson.push_back({ pt.x, pt.y, pt.z });
    }

    nlohmann::json cmdJson = {
        {          "type",      "UpdateCurvePoints" },
        {       "version",                        1 },
        {     "assetGuid",     assetGuid.toString() },
        { "controlPoints",                  ptsJson },
        {     "mergeGuid", dragMergeGuid.toString() }
    };
    if (includeFlags)
    {
        cmdJson["closed"]      = closed;
        cmdJson["interpolate"] = interpolate;
    }

    gatedDatabase.execute(Polyglot::Node(cmdJson));
    recordUndoSizes(undoStack);
}

bool CurvePointGizmoController::projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const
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

void CurvePointGizmoController::render(GatedDatabase& gatedDatabase, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!active)
    {
        return;
    }

    if (!dragging && (needsRefresh || undoStack.getUndoHistory().size() != undoCount || undoStack.getRedoHistory().size() != redoCount))
    {
        refresh(gatedDatabase, undoStack);
        if (!active)
        {
            return;
        }
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + 40.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));

    bool done         = false;
    bool flagsChanged = false;
    bool ptEdited     = false;

    if (ImGui::Begin("Edit Curve Points##CurvePointGizmoOverlay", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
    {
        ImGui::Text("%s (%zu points) - Selected: #%zu", CurveAsset::KindToString(curveKind).c_str(), controlPoints.size(), selectedIndex + 1);

        glm::dvec3& selPt = controlPoints[selectedIndex];
        double      xyz[3]{ selPt.x, selPt.y, selPt.z };
        ImGui::SetNextItemWidth(220.0f);
        if (ImGui::DragScalarN("XYZ", ImGuiDataType_Double, xyz, 3, 0.05f, nullptr, nullptr, "%.3f"))
        {
            selPt    = glm::dvec3(xyz[0], xyz[1], xyz[2]);
            ptEdited = true;
        }

        if (curveKind == CurveKind::Polyline || curveKind == CurveKind::Spline)
        {
            if (ImGui::Button("Add Point"))
            {
                glm::dvec3 nextPt = controlPoints.back() + glm::dvec3(1.0, 0.0, 0.0);
                if (controlPoints.size() >= 2)
                {
                    glm::dvec3 dir = controlPoints.back() - controlPoints[controlPoints.size() - 2];
                    if (glm::length(dir) > 1e-6)
                    {
                        nextPt = controlPoints.back() + dir;
                    }
                }
                controlPoints.push_back(nextPt);
                selectedIndex = controlPoints.size() - 1;
                dragMergeGuid = CADacomb::GUID::random();
                commitPoints(gatedDatabase, undoStack, false);
            }

            ImGui::SameLine();
            bool canDelete = controlPoints.size() > (closed ? 3 : 2);
            ImGui::BeginDisabled(!canDelete);
            if (ImGui::Button("Delete Point"))
            {
                controlPoints.erase(controlPoints.begin() + static_cast<std::ptrdiff_t>(selectedIndex));
                if (selectedIndex >= controlPoints.size())
                {
                    selectedIndex = controlPoints.size() - 1;
                }
                dragMergeGuid = CADacomb::GUID::random();
                commitPoints(gatedDatabase, undoStack, false);
            }
            ImGui::EndDisabled();

            if (ImGui::Checkbox("Closed", &closed))
            {
                flagsChanged = true;
            }
            if (curveKind == CurveKind::Spline)
            {
                ImGui::SameLine();
                if (ImGui::Checkbox("Interpolate", &interpolate))
                {
                    flagsChanged = true;
                }
            }
        }

        done = ImGui::Button("Done");
    }
    ImGui::End();

    if (ptEdited)
    {
        commitPoints(gatedDatabase, undoStack, false);
    }
    if (flagsChanged)
    {
        dragMergeGuid = CADacomb::GUID::random();
        commitPoints(gatedDatabase, undoStack, true);
    }

    if (done || (!ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape)))
    {
        deactivate();
        return;
    }

    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    glm::vec2   vpOrigin(viewport->Pos.x, viewport->Pos.y);
    ImGuiIO&    io = ImGui::GetIO();

    std::vector<glm::vec2> screenPts(controlPoints.size());
    std::vector<bool>      visiblePts(controlPoints.size(), false);
    for (size_t i = 0; i < controlPoints.size(); i++)
    {
        glm::dvec3 worldPt = glm::dvec3(assetTransform * glm::dvec4(controlPoints[i], 1.0));
        visiblePts[i]      = projectToScreen(worldPt, sceneData, vpOrigin, screenPts[i]);
    }

    if (curveKind == CurveKind::Spline)
    {
        for (size_t i = 0; i + 1 < controlPoints.size(); i++)
        {
            if (visiblePts[i] && visiblePts[i + 1])
            {
                drawList->AddLine(ImVec2(screenPts[i].x, screenPts[i].y), ImVec2(screenPts[i + 1].x, screenPts[i + 1].y), IM_COL32(255, 255, 255, 90), 1.0f);
            }
        }
    }

    if (!io.WantCaptureMouse && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        float  bestDistSq = 12.0f * 12.0f;
        size_t bestIdx    = selectedIndex;
        bool   found      = false;
        for (size_t i = 0; i < controlPoints.size(); i++)
        {
            if (!visiblePts[i])
            {
                continue;
            }
            float dx = io.MousePos.x - screenPts[i].x;
            float dy = io.MousePos.y - screenPts[i].y;
            float d2 = dx * dx + dy * dy;
            if (d2 < bestDistSq)
            {
                bestDistSq = d2;
                bestIdx    = i;
                found      = true;
            }
        }
        if (found)
        {
            selectedIndex = bestIdx;
            dragMergeGuid = CADacomb::GUID::random();
        }
    }

    for (size_t i = 0; i < controlPoints.size(); i++)
    {
        if (!visiblePts[i])
        {
            continue;
        }
        bool  isSel  = (i == selectedIndex);
        ImU32 fill   = isSel ? IM_COL32(255, 165, 20, 255) : IM_COL32(55, 215, 255, 230);
        ImU32 border = IM_COL32(15, 20, 28, 255);
        float radius = isSel ? 7.0f : 5.5f;
        drawList->AddCircleFilled(ImVec2(screenPts[i].x, screenPts[i].y), radius, fill, 16);
        drawList->AddCircle(ImVec2(screenPts[i].x, screenPts[i].y), radius, border, 16, 1.5f);
    }

    if (!dragging)
    {
        dragMergeGuid = CADacomb::GUID::random();
    }

    glm::dvec3 selectedWorld = glm::dvec3(assetTransform * glm::dvec4(controlPoints[selectedIndex], 1.0));
    glm::mat4  gizmoMatrix(1.0f);
    gizmoMatrix[3] = glm::vec4(glm::vec3(selectedWorld), 1.0f);

    glm::mat4 view       = sceneData.viewMatrix;
    glm::mat4 projection = sceneData.projectionMatrix;
    if (projection[1][1] < 0.0f)
    {
        projection[1][1] = -projection[1][1];
    }

    float snap[3] = { 0.5f, 0.5f, 0.5f };
    ImGuizmo::SetOrthographic(projection[3][3] == 1.0f);
    ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
    ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, sceneData.resolution.x, sceneData.resolution.y);
    bool manipulated = ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), ImGuizmo::TRANSLATE, ImGuizmo::WORLD, glm::value_ptr(gizmoMatrix), nullptr, io.KeyCtrl ? snap : nullptr);

    bool isUsing = ImGuizmo::IsUsing();
    if (isUsing && manipulated)
    {
        glm::dvec3 newWorld(gizmoMatrix[3].x, gizmoMatrix[3].y, gizmoMatrix[3].z);
        glm::dvec3 newLocal          = glm::dvec3(glm::inverse(assetTransform) * glm::dvec4(newWorld, 1.0));
        controlPoints[selectedIndex] = newLocal;
        commitPoints(gatedDatabase, undoStack, false);
    }
    dragging = isUsing;
}
