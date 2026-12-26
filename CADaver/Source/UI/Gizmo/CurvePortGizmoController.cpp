#include "UI/Gizmo/CurvePortGizmoController.h"

#include "CADacomb/Core/Util/Ray.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Utility/MatrixJson.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <nlohmann/json.hpp>

CurvePortGizmoController::CurvePortGizmoController() {}

CurvePortGizmoController::~CurvePortGizmoController() {}

bool CurvePortGizmoController::isInteracting() const
{
    return draggingSlide || draggingTwist || hoveringHandle;
}

bool CurvePortGizmoController::render(GatedDatabase& gatedDatabase, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData, const CADacomb::GUID& focusAssetGuid)
{
    hoveringHandle = false;
    bool modified  = false;

    if (focusAssetGuid.isEmpty())
    {
        relevant        = false;
        draggingSlide   = false;
        draggingTwist   = false;
        targetAssetGuid = CADacomb::GUID();
        return false;
    }

    if (!draggingSlide && !draggingTwist && (focusAssetGuid != targetAssetGuid || gatedDatabase.getStateRevision() != lastStateRevision))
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

    glm::dvec3 portOrigin   = glm::dvec3(portWorldTransform[3]);
    glm::dvec3 portNormal   = glm::normalize(glm::dvec3(portWorldTransform[0]));
    glm::dvec3 portBinormal = glm::normalize(glm::dvec3(portWorldTransform[1]));
    glm::dvec3 portTangent  = glm::normalize(glm::dvec3(portWorldTransform[2]));

    double     ringRadius   = computeRingWorldRadius(portOrigin, sceneData);
    glm::dvec3 twistKnobPos = portOrigin + portNormal * ringRadius;

    glm::vec2 portScreen(0.0f);
    glm::vec2 knobScreen(0.0f);
    bool      portVisible = projectToScreen(portOrigin, sceneData, viewportOrigin, portScreen);
    bool      knobVisible = projectToScreen(twistKnobPos, sceneData, viewportOrigin, knobScreen);

    const int           ringSegments = 32;
    const double        twoPi        = 6.28318530717958647692;
    std::vector<ImVec2> ringPoints;
    ringPoints.reserve(static_cast<size_t>(ringSegments + 1));
    float minRingDist = std::numeric_limits<float>::max();

    for (int i = 0; i <= ringSegments; i++)
    {
        double     angle   = twoPi * (static_cast<double>(i) / static_cast<double>(ringSegments));
        glm::dvec3 worldPt = portOrigin + (std::cos(angle) * portNormal + std::sin(angle) * portBinormal) * ringRadius;
        glm::vec2  screenPt(0.0f);
        if (projectToScreen(worldPt, sceneData, viewportOrigin, screenPt))
        {
            ringPoints.emplace_back(screenPt.x, screenPt.y);
            minRingDist = std::min(minRingDist, glm::length(mouseScreen - screenPt));
        }
    }

    bool hoveredSlide = portVisible && !io.WantCaptureMouse && !draggingTwist && (glm::length(mouseScreen - portScreen) <= 12.0f);
    bool hoveredTwist = !hoveredSlide && !io.WantCaptureMouse && !draggingSlide && ((knobVisible && glm::length(mouseScreen - knobScreen) <= 12.0f) || minRingDist <= 8.0f);
    hoveringHandle    = hoveredSlide || hoveredTwist;

    if (hoveredSlide && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        draggingSlide = true;
        dragMergeGuid = CADacomb::GUID::random();
    }
    else if (hoveredTwist && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        twistDragOrigin        = portOrigin;
        twistDragNormal        = portNormal;
        twistDragBinormal      = portBinormal;
        twistDragTangent       = portTangent;
        curveTwistStartRadians = curveTwistRadians;
        if (computeTwistAngleFromMouse(mouseLocal, sceneData, twistDragStartAngle))
        {
            draggingTwist = true;
            dragMergeGuid = CADacomb::GUID::random();
        }
    }

    if (draggingSlide)
    {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            double newProgress = findClosestScreenCurveProgress(mouseScreen, sceneData, viewportOrigin);
            if (std::abs(newProgress - curveProgress) > 1e-5)
            {
                curveProgress = newProgress;
                commitCurveParameters(gatedDatabase, undoStack, curveProgress, curveTwistRadians);
                modified           = true;
                portWorldTransform = parentWorldTransform * sampler.getTransform(curveProgress, curveTwistRadians);
                portOrigin         = glm::dvec3(portWorldTransform[3]);
                portNormal         = glm::normalize(glm::dvec3(portWorldTransform[0]));
                portBinormal       = glm::normalize(glm::dvec3(portWorldTransform[1]));
                twistKnobPos       = portOrigin + portNormal * ringRadius;
                portVisible        = projectToScreen(portOrigin, sceneData, viewportOrigin, portScreen);
                knobVisible        = projectToScreen(twistKnobPos, sceneData, viewportOrigin, knobScreen);
            }
        }
        else
        {
            draggingSlide = false;
        }
    }
    else if (draggingTwist)
    {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            double currentAngle = 0.0;
            if (computeTwistAngleFromMouse(mouseLocal, sceneData, currentAngle))
            {
                double delta = currentAngle - twistDragStartAngle;
                if (io.KeyCtrl)
                {
                    double step = glm::radians(15.0);
                    delta       = std::round(delta / step) * step;
                }

                double newTwist = curveTwistStartRadians + delta;
                if (std::abs(newTwist - curveTwistRadians) > 1e-5)
                {
                    curveTwistRadians = newTwist;
                    commitCurveParameters(gatedDatabase, undoStack, curveProgress, curveTwistRadians);
                    modified           = true;
                    portWorldTransform = parentWorldTransform * sampler.getTransform(curveProgress, curveTwistRadians);
                    portNormal         = glm::normalize(glm::dvec3(portWorldTransform[0]));
                    twistKnobPos       = portOrigin + portNormal * ringRadius;
                    knobVisible        = projectToScreen(twistKnobPos, sceneData, viewportOrigin, knobScreen);
                }
            }
        }
        else
        {
            draggingTwist = false;
        }
    }

    ImU32 ringColor   = (draggingTwist || hoveredTwist) ? IM_COL32(255, 196, 40, 255) : IM_COL32(90, 175, 255, 210);
    ImU32 borderColor = IM_COL32(15, 20, 28, 255);

    if (ringPoints.size() >= 2)
    {
        drawList->AddPolyline(ringPoints.data(), static_cast<int>(ringPoints.size()), ringColor, ImDrawFlags_None, 2.5f);
    }

    if (portVisible && knobVisible)
    {
        drawList->AddLine(ImVec2(portScreen.x, portScreen.y), ImVec2(knobScreen.x, knobScreen.y), ringColor, 2.0f);
        drawList->AddCircleFilled(ImVec2(knobScreen.x, knobScreen.y), 6.5f, ringColor);
        drawList->AddCircle(ImVec2(knobScreen.x, knobScreen.y), 6.5f, borderColor, 0, 1.5f);
    }

    if (portVisible)
    {
        ImU32 slideColor = (draggingSlide || hoveredSlide) ? IM_COL32(255, 196, 40, 255) : IM_COL32(50, 210, 255, 255);
        drawList->AddCircleFilled(ImVec2(portScreen.x, portScreen.y), 8.5f, slideColor);
        drawList->AddCircle(ImVec2(portScreen.x, portScreen.y), 8.5f, borderColor, 0, 2.0f);
    }

    return modified;
}

void CurvePortGizmoController::refreshTarget(GatedDatabase& gatedDatabase, UndoStack& undoStack, const CADacomb::GUID& focusAssetGuid)
{
    targetAssetGuid   = focusAssetGuid;
    lastStateRevision = gatedDatabase.getStateRevision();

    nlohmann::json connectionsRes = gatedDatabase
                                      .execute({
                                        {    "type",       "GetNodeConnections" },
                                        { "version",                          1 },
                                        {    "node", targetAssetGuid.toString() }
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
        if (conn.at("Mode").get<std::string>() == "Attach" && conn.at("ChildNodeId").get<std::string>() == targetAssetGuid.toString())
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
    lastStateRevision = gatedDatabase.getStateRevision();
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

bool CurvePortGizmoController::computeTwistAngleFromMouse(const glm::vec2& mouseLocal, const Vulcant::Toolkit::SceneData& sceneData, double& outAngle) const
{
    CADacomb::Ray ray   = CADacomb::Ray::fromScreen(mouseLocal, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
    double        denom = glm::dot(ray.getDirection(), twistDragTangent);
    if (std::abs(denom) < 1e-5)
    {
        return false;
    }

    double     t   = glm::dot(twistDragOrigin - ray.getOrigin(), twistDragTangent) / denom;
    glm::dvec3 hit = ray.getOrigin() + t * ray.getDirection();
    glm::dvec3 v   = hit - twistDragOrigin;
    if (glm::length(v) < 1e-8)
    {
        return false;
    }

    outAngle = std::atan2(glm::dot(v, twistDragBinormal), glm::dot(v, twistDragNormal));
    return true;
}

double CurvePortGizmoController::computeRingWorldRadius(const glm::dvec3& origin, const Vulcant::Toolkit::SceneData& sceneData) const
{
    double projY = std::abs(static_cast<double>(sceneData.projectionMatrix[1][1]));
    if (projY < 1e-5)
    {
        return 0.5;
    }

    bool isOrtho = (std::abs(sceneData.projectionMatrix[3][3] - 1.0f) < 1e-4f) && (std::abs(sceneData.projectionMatrix[2][3]) < 1e-4f);
    if (isOrtho)
    {
        return std::max(0.05, 0.12 / projY);
    }

    double dist = glm::length(glm::dvec3(sceneData.cameraPos) - origin);
    return std::max(0.05, (dist / projY) * 0.12);
}

void CurvePortGizmoController::recordUndoSizes(UndoStack& undoStack)
{
    undoCount = undoStack.getUndoHistory().size();
    redoCount = undoStack.getRedoHistory().size();
}
