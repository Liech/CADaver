#include "UI/Gizmo/CurvePortGizmoController.h"

#include "Execution/GatedDatabase.h"
#include "Execution/UndoStack.h"
#include "Utility/MatrixJson.h"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <ImGuizmo.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <nlohmann/json.hpp>

CurvePortGizmoController::CurvePortGizmoController() {}

CurvePortGizmoController::~CurvePortGizmoController() {}

bool CurvePortGizmoController::isInteracting() const
{
    return draggingSlide || draggingTwist || hoveringSlide;
}

void CurvePortGizmoController::render(GatedDatabase& gatedDatabase, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData)
{
    hoveringSlide = false;

    if (!draggingSlide && !draggingTwist)
    {
        refreshSelection(gatedDatabase, undoStack);
    }

    if (!relevant)
    {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    glm::vec2            viewportOrigin(viewport->Pos.x, viewport->Pos.y);
    ImDrawList*          drawList = ImGui::GetBackgroundDrawList();
    ImGuiIO&             io       = ImGui::GetIO();

    glm::dvec3 portWorldPos = glm::dvec3(portWorldTransform[3]);
    glm::vec2  portScreen(0.0f);
    bool       portVisible = projectToScreen(portWorldPos, sceneData, viewportOrigin, portScreen);

    if (portVisible)
    {
        float distToHandle = glm::length(glm::vec2(io.MousePos.x, io.MousePos.y) - portScreen);
        hoveringSlide      = distToHandle <= 12.0f && !io.WantCaptureMouse && !draggingTwist;

        if (hoveringSlide && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            draggingSlide = true;
            dragMergeGuid = CADacomb::GUID::random();
        }

        if (draggingSlide)
        {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                double newProgress = findClosestScreenCurveProgress(glm::vec2(io.MousePos.x, io.MousePos.y), sceneData, viewportOrigin);
                if (std::abs(newProgress - curveProgress) > 1e-5)
                {
                    curveProgress = newProgress;
                    commitCurveParameters(gatedDatabase, undoStack, curveProgress, curveTwistRadians);
                    portWorldTransform = parentWorldTransform * sampler.getTransform(curveProgress, curveTwistRadians);
                    portWorldPos       = glm::dvec3(portWorldTransform[3]);
                    portVisible        = projectToScreen(portWorldPos, sceneData, viewportOrigin, portScreen);
                }
            }
            else
            {
                draggingSlide = false;
            }
        }

        ImU32 fillColor   = (draggingSlide || hoveringSlide) ? IM_COL32(255, 196, 40, 255) : IM_COL32(50, 210, 255, 255);
        ImU32 borderColor = IM_COL32(15, 20, 28, 255);
        drawList->AddCircleFilled(ImVec2(portScreen.x, portScreen.y), 8.0f, fillColor);
        drawList->AddCircle(ImVec2(portScreen.x, portScreen.y), 8.0f, borderColor, 0, 2.0f);
    }

    if (draggingSlide)
    {
        return;
    }

    if (!draggingTwist)
    {
        twistGizmoStart        = portWorldTransform;
        twistGizmoCurrent      = twistGizmoStart;
        curveTwistStartRadians = curveTwistRadians;
        dragMergeGuid          = CADacomb::GUID::random();
    }

    glm::mat4 view       = sceneData.viewMatrix;
    glm::mat4 projection = sceneData.projectionMatrix;
    if (projection[1][1] < 0.0f)
    {
        projection[1][1] = -projection[1][1];
    }

    glm::mat4 gizmoMatrix(twistGizmoCurrent);
    float     snap[3] = { 15.0f, 15.0f, 15.0f };
    ImGuizmo::SetID(1);
    ImGuizmo::SetOrthographic(projection[3][3] == 1.0f);
    ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
    ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, sceneData.resolution.x, sceneData.resolution.y);
    bool manipulated =
      ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), ImGuizmo::ROTATE_Z, ImGuizmo::LOCAL, glm::value_ptr(gizmoMatrix), nullptr, ImGui::GetIO().KeyCtrl ? snap : nullptr);

    bool       isUsing = ImGuizmo::IsUsing();
    glm::dmat4 current(gizmoMatrix);
    if (isUsing && (manipulated || current != twistGizmoCurrent))
    {
        twistGizmoCurrent = current;
        glm::dvec3 startX = glm::normalize(glm::dvec3(twistGizmoStart[0]));
        glm::dvec3 startY = glm::normalize(glm::dvec3(twistGizmoStart[1]));
        glm::dvec3 currX  = glm::normalize(glm::dvec3(twistGizmoCurrent[0]));
        double     delta  = std::atan2(glm::dot(currX, startY), glm::dot(currX, startX));

        curveTwistRadians  = curveTwistStartRadians + delta;
        portWorldTransform = parentWorldTransform * sampler.getTransform(curveProgress, curveTwistRadians);
        commitCurveParameters(gatedDatabase, undoStack, curveProgress, curveTwistRadians);
    }
    draggingTwist = isUsing;
}

void CurvePortGizmoController::refreshSelection(GatedDatabase& gatedDatabase, UndoStack& undoStack)
{
    nlohmann::json selRes = gatedDatabase
                              .execute({
                                {    "type", "GetSelectedAssets" },
                                { "version",                   1 }
    })
                              .toJson();
    if (selRes.at("type").get<std::string>() != "GetSelectedAssets")
    {
        relevant = false;
        return;
    }

    const nlohmann::json& selected = selRes.at("selectedAssets");
    if (selected.size() != 1)
    {
        relevant          = false;
        selectedAssetGuid = CADacomb::GUID();
        return;
    }

    CADacomb::GUID candidateGuid(selected.at(0).get<std::string>());
    selectedAssetGuid = candidateGuid;

    nlohmann::json connectionsRes = gatedDatabase
                                      .execute({
                                        {    "type",         "GetNodeConnections" },
                                        { "version",                            1 },
                                        {    "node", selectedAssetGuid.toString() }
    })
                                      .toJson();
    if (connectionsRes.at("type").get<std::string>() != "GetNodeConnections")
    {
        relevant = false;
        return;
    }

    attachmentGuid = CADacomb::GUID();
    CADacomb::GUID      parentNodeGuid;
    CADacomb::GUID      parentPortGuid;
    std::vector<double> parentParams;

    for (const nlohmann::json& conn : connectionsRes.at("connections"))
    {
        if (conn.at("Mode").get<std::string>() == "Attach" && conn.at("ChildNodeId").get<std::string>() == selectedAssetGuid.toString())
        {
            attachmentGuid = CADacomb::GUID(conn.at("Id").get<std::string>());
            parentNodeGuid = CADacomb::GUID(conn.at("ParentNodeId").get<std::string>());
            parentPortGuid = CADacomb::GUID(conn.at("ParentPortId").get<std::string>());
            parentParams   = conn.at("ParentParameters").get<std::vector<double>>();
            break;
        }
    }

    if (attachmentGuid.isEmpty() || parentParams.size() != 2)
    {
        relevant = false;
        return;
    }

    nlohmann::json portsRes = gatedDatabase
                                .execute({
                                  {    "type",            "GetNodePorts" },
                                  { "version",                         1 },
                                  {    "node", parentNodeGuid.toString() }
    })
                                .toJson();
    if (portsRes.at("type").get<std::string>() != "GetNodePorts")
    {
        relevant = false;
        return;
    }

    bool foundCurvePort = false;
    for (const nlohmann::json& portJson : portsRes.at("ports"))
    {
        if (portJson.at("Id").get<std::string>() == parentPortGuid.toString() && portJson.at("ClassName").get<std::string>() == "CurvePort")
        {
            sampler.fromJson(portJson.at("Sampler"));
            foundCurvePort = true;
            break;
        }
    }

    if (!foundCurvePort)
    {
        relevant = false;
        return;
    }

    Polyglot::Node parentTransformRes = gatedDatabase.execute({
      {    "type",            "GetTransform" },
      { "version",                         1 },
      {    "node", parentNodeGuid.toString() }
    });
    if (parentTransformRes["type"].asString() != "GetTransform")
    {
        relevant = false;
        return;
    }

    parentWorldTransform = MatrixJson::fromJson(parentTransformRes["transform"].toJson());
    curveProgress        = parentParams[0];
    curveTwistRadians    = parentParams[1];
    portWorldTransform   = parentWorldTransform * sampler.getTransform(curveProgress, curveTwistRadians);
    rebuildWorldCurveSamples();
    recordUndoSizes(undoStack);
    relevant = true;
}

void CurvePortGizmoController::rebuildWorldCurveSamples()
{
    curveSampledWorldPoints.clear();
    curveSampledArcLengths.clear();
    curveTotalLength = 0.0;

    const size_t steps = 64;
    curveSampledWorldPoints.reserve(steps + 1);
    curveSampledArcLengths.reserve(steps + 1);

    for (size_t i = 0; i <= steps; i++)
    {
        double     s       = static_cast<double>(i) / static_cast<double>(steps);
        glm::dvec3 localPt = glm::dvec3(sampler.getTransform(s)[3]);
        glm::dvec3 worldPt = glm::dvec3(parentWorldTransform * glm::dvec4(localPt, 1.0));
        if (!curveSampledWorldPoints.empty())
        {
            curveTotalLength += glm::length(worldPt - curveSampledWorldPoints.back());
        }
        curveSampledWorldPoints.push_back(worldPt);
        curveSampledArcLengths.push_back(curveTotalLength);
    }
}

void CurvePortGizmoController::commitCurveParameters(GatedDatabase& gatedDatabase, UndoStack& undoStack, double progress, double twistRadians)
{
    gatedDatabase.execute({
      {             "type",                      "UpdateConnectionParameters" },
      {          "version",                                                 1 },
      {       "connection",                         attachmentGuid.toString() },
      { "parentParameters", nlohmann::json::array({ progress, twistRadians }) },
      {  "childParameters",                           nlohmann::json::array() },
      {        "mergeGuid",                          dragMergeGuid.toString() }
    });
    recordUndoSizes(undoStack);
}

bool CurvePortGizmoController::projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const
{
    glm::mat4 projection = sceneData.projectionMatrix;
    if (projection[1][1] < 0.0f)
    {
        projection[1][1] = -projection[1][1];
    }

    glm::vec4 clip = projection * sceneData.viewMatrix * glm::vec4(glm::vec3(worldPt), 1.0f);
    if (clip.w <= 1e-5f)
    {
        return false;
    }

    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    if (ndc.z < -1.0f || ndc.z > 1.0f)
    {
        return false;
    }

    outScreen.x = viewportOrigin.x + (ndc.x * 0.5f + 0.5f) * sceneData.resolution.x;
    outScreen.y = viewportOrigin.y + (1.0f - (ndc.y * 0.5f + 0.5f)) * sceneData.resolution.y;
    return true;
}

double CurvePortGizmoController::findClosestScreenCurveProgress(const glm::vec2& mousePos, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin) const
{
    if (curveSampledWorldPoints.size() < 2 || curveTotalLength <= 1e-12)
    {
        return curveProgress;
    }

    float  bestDistSq    = std::numeric_limits<float>::max();
    double bestArcLength = curveProgress * curveTotalLength;

    for (size_t i = 0; i + 1 < curveSampledWorldPoints.size(); i++)
    {
        glm::vec2 sA(0.0f);
        glm::vec2 sB(0.0f);
        if (!projectToScreen(curveSampledWorldPoints[i], sceneData, viewportOrigin, sA) || !projectToScreen(curveSampledWorldPoints[i + 1], sceneData, viewportOrigin, sB))
        {
            continue;
        }

        glm::vec2 seg   = sB - sA;
        float     segL2 = glm::dot(seg, seg);
        float     alpha = 0.0f;
        if (segL2 > 1e-6f)
        {
            alpha = std::clamp(glm::dot(mousePos - sA, seg) / segL2, 0.0f, 1.0f);
        }

        glm::vec2 proj   = sA + alpha * seg;
        glm::vec2 diff   = mousePos - proj;
        float     distSq = glm::dot(diff, diff);
        if (distSq < bestDistSq)
        {
            bestDistSq    = distSq;
            bestArcLength = glm::mix(curveSampledArcLengths[i], curveSampledArcLengths[i + 1], static_cast<double>(alpha));
        }
    }

    return std::clamp(bestArcLength / curveTotalLength, 0.0, 1.0);
}

void CurvePortGizmoController::recordUndoSizes(UndoStack& undoStack)
{
    undoCount = undoStack.getUndoHistory().size();
    redoCount = undoStack.getRedoHistory().size();
}
