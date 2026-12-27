#include "UI/Curve/CurveDrawController.h"

#include "CADacomb/Core/Util/Ray.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Edge.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Geometry/Curve/CurveAsset.h"

#include <imgui.h>

#include <ImGuizmo.h>
#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

CurveDrawController::CurveDrawController() {}

CurveDrawController::~CurveDrawController() {}

void CurveDrawController::activate(CurveKind initialKind)
{
    curveKind   = initialKind;
    planeMode   = CurveDrawPlane::XY;
    planeOffset = 0.0;
    placedPoints.clear();
    closed      = false;
    interpolate = true;
    active      = true;
}

void CurveDrawController::activateOnPlane(const glm::dvec3& originWorld, const glm::dvec3& normalWorld, CurveKind initialKind)
{
    curveKind    = initialKind;
    planeMode    = CurveDrawPlane::Custom;
    customOrigin = originWorld;
    double len   = glm::length(normalWorld);
    customNormal = (len > 1e-12) ? (normalWorld / len) : glm::dvec3(0.0, 0.0, 1.0);
    planeOffset  = 0.0;
    placedPoints.clear();
    closed      = false;
    interpolate = true;
    active      = true;
}

void CurveDrawController::deactivate()
{
    active = false;
    placedPoints.clear();
}

bool CurveDrawController::isActive() const
{
    return active;
}

void CurveDrawController::getActivePlane(glm::dvec3& outOrigin, glm::dvec3& outNormal, glm::dvec3& outXAxis, glm::dvec3& outYAxis) const
{
    if (planeMode == CurveDrawPlane::XY)
    {
        outNormal = glm::dvec3(0.0, 0.0, 1.0);
        outOrigin = glm::dvec3(0.0, 0.0, planeOffset);
        outXAxis  = glm::dvec3(1.0, 0.0, 0.0);
        outYAxis  = glm::dvec3(0.0, 1.0, 0.0);
    }
    else if (planeMode == CurveDrawPlane::XZ)
    {
        outNormal = glm::dvec3(0.0, 1.0, 0.0);
        outOrigin = glm::dvec3(0.0, planeOffset, 0.0);
        outXAxis  = glm::dvec3(1.0, 0.0, 0.0);
        outYAxis  = glm::dvec3(0.0, 0.0, 1.0);
    }
    else if (planeMode == CurveDrawPlane::YZ)
    {
        outNormal = glm::dvec3(1.0, 0.0, 0.0);
        outOrigin = glm::dvec3(planeOffset, 0.0, 0.0);
        outXAxis  = glm::dvec3(0.0, 1.0, 0.0);
        outYAxis  = glm::dvec3(0.0, 0.0, 1.0);
    }
    else
    {
        outOrigin      = customOrigin;
        outNormal      = customNormal;
        glm::dvec3 ref = (std::abs(outNormal.y) < 0.9) ? glm::dvec3(0.0, 1.0, 0.0) : glm::dvec3(1.0, 0.0, 0.0);
        outXAxis       = glm::normalize(glm::cross(ref, outNormal));
        outYAxis       = glm::normalize(glm::cross(outNormal, outXAxis));
    }
}

bool CurveDrawController::intersectWorkPlane(const glm::vec2& mousePos, const Vulcant::Toolkit::SceneData& sceneData, glm::dvec3& outPoint) const
{
    if (sceneData.resolution.x <= 0.0f || sceneData.resolution.y <= 0.0f)
    {
        return false;
    }

    glm::dvec3 planeOrigin;
    glm::dvec3 planeNormal;
    glm::dvec3 xAxis;
    glm::dvec3 yAxis;
    getActivePlane(planeOrigin, planeNormal, xAxis, yAxis);

    CADacomb::Ray ray   = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);
    double        denom = glm::dot(ray.getDirection(), planeNormal);
    if (std::abs(denom) < 1e-8)
    {
        return false;
    }

    double t = glm::dot(planeOrigin - ray.getOrigin(), planeNormal) / denom;
    if (t < 0.0)
    {
        return false;
    }

    outPoint = ray.getOrigin() + ray.getDirection() * t;
    return true;
}

bool CurveDrawController::projectToScreen(const glm::dvec3& worldPt, const Vulcant::Toolkit::SceneData& sceneData, const glm::vec2& viewportOrigin, glm::vec2& outScreen) const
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

void CurveDrawController::drawPreview(const Vulcant::Toolkit::SceneData& sceneData, bool hasHover, const glm::dvec3& hoverPoint) const
{
    ImDrawList*          drawList = ImGui::GetBackgroundDrawList();
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    glm::vec2            vpOrigin(viewport->Pos.x, viewport->Pos.y);

    ImU32 lineCol  = IM_COL32(55, 225, 255, 235);
    ImU32 pointCol = IM_COL32(255, 190, 40, 255);

    auto drawSeg = [&](const glm::dvec3& a, const glm::dvec3& b, ImU32 col, float thickness)
    {
        glm::vec2 sa;
        glm::vec2 sb;
        if (projectToScreen(a, sceneData, vpOrigin, sa) && projectToScreen(b, sceneData, vpOrigin, sb))
        {
            drawList->AddLine(ImVec2(sa.x, sa.y), ImVec2(sb.x, sb.y), col, thickness);
        }
    };

    if (hasHover)
    {
        glm::vec2 sHover;
        if (projectToScreen(hoverPoint, sceneData, vpOrigin, sHover))
        {
            drawList->AddCircle(ImVec2(sHover.x, sHover.y), 6.0f, lineCol, 16, 1.5f);
        }
    }

    for (const glm::dvec3& pt : placedPoints)
    {
        glm::vec2 sPt;
        if (projectToScreen(pt, sceneData, vpOrigin, sPt))
        {
            drawList->AddCircleFilled(ImVec2(sPt.x, sPt.y), 4.5f, pointCol, 12);
        }
    }

    if (placedPoints.empty())
    {
        return;
    }

    if (curveKind == CurveKind::Line)
    {
        if (hasHover)
        {
            drawSeg(placedPoints[0], hoverPoint, lineCol, 2.5f);
        }
    }
    else if (curveKind == CurveKind::Rectangle)
    {
        if (hasHover)
        {
            glm::dvec3 origin;
            glm::dvec3 normal;
            glm::dvec3 xAxis;
            glm::dvec3 yAxis;
            getActivePlane(origin, normal, xAxis, yAxis);

            glm::dvec3 p0 = placedPoints[0];
            glm::dvec3 d  = hoverPoint - p0;
            glm::dvec3 p1 = p0 + xAxis * glm::dot(d, xAxis);
            glm::dvec3 p3 = p0 + yAxis * glm::dot(d, yAxis);
            glm::dvec3 p2 = p1 + (p3 - p0);

            drawSeg(p0, p1, lineCol, 2.5f);
            drawSeg(p1, p2, lineCol, 2.5f);
            drawSeg(p2, p3, lineCol, 2.5f);
            drawSeg(p3, p0, lineCol, 2.5f);
        }
    }
    else if (curveKind == CurveKind::Circle)
    {
        if (hasHover)
        {
            glm::dvec3 origin;
            glm::dvec3 normal;
            glm::dvec3 xAxis;
            glm::dvec3 yAxis;
            getActivePlane(origin, normal, xAxis, yAxis);

            glm::dvec3 center = placedPoints[0];
            double     radius = glm::length(hoverPoint - center);
            if (radius > 1e-6)
            {
                const int  segs = 48;
                glm::dvec3 prev = center + xAxis * radius;
                for (int i = 1; i <= segs; i++)
                {
                    double     angle = (2.0 * 3.14159265358979323846 * static_cast<double>(i)) / static_cast<double>(segs);
                    glm::dvec3 curr  = center + (xAxis * std::cos(angle) + yAxis * std::sin(angle)) * radius;
                    drawSeg(prev, curr, lineCol, 2.5f);
                    prev = curr;
                }
            }
        }
    }
    else if (curveKind == CurveKind::Spline)
    {
        for (size_t i = 0; i + 1 < placedPoints.size(); i++)
        {
            drawSeg(placedPoints[i], placedPoints[i + 1], IM_COL32(255, 255, 255, 75), 1.0f);
        }

        std::vector<glm::dvec3> splinePts = placedPoints;
        if (hasHover && (splinePts.empty() || glm::length(hoverPoint - splinePts.back()) > 1e-6))
        {
            splinePts.push_back(hoverPoint);
        }

        bool previewClosed = closed && (splinePts.size() >= 3);
        if (splinePts.size() >= 2)
        {
            try
            {
                CADacomb::CAD::KernelSm              kernel;
                std::unique_ptr<CADacomb::CAD::Edge> edge  = kernel.getCurveBuilder().createSpline(splinePts, interpolate, previewClosed);
                std::pair<double, double>            range = edge->getParameterRange();
                size_t                               segs  = std::max<size_t>(32, splinePts.size() * 16);
                double                               t0    = range.first;
                double                               tSpan = range.second - range.first;
                glm::dvec3                           prev  = edge->evaluatePoint(t0);
                for (size_t i = 1; i <= segs; i++)
                {
                    double     t    = t0 + tSpan * (static_cast<double>(i) / static_cast<double>(segs));
                    glm::dvec3 curr = edge->evaluatePoint(t);
                    drawSeg(prev, curr, lineCol, 2.5f);
                    prev = curr;
                }
            }
            catch (const std::exception&)
            {
                for (size_t i = 0; i + 1 < splinePts.size(); i++)
                {
                    drawSeg(splinePts[i], splinePts[i + 1], lineCol, 2.5f);
                }
            }
        }
    }
    else
    {
        for (size_t i = 0; i + 1 < placedPoints.size(); i++)
        {
            drawSeg(placedPoints[i], placedPoints[i + 1], lineCol, 2.5f);
        }
        if (hasHover)
        {
            drawSeg(placedPoints.back(), hoverPoint, IM_COL32(55, 225, 255, 160), 2.0f);
        }
        if (closed && placedPoints.size() >= 3)
        {
            drawSeg(placedPoints.back(), placedPoints.front(), IM_COL32(55, 225, 255, 160), 2.0f);
        }
    }
}

void CurveDrawController::commitCurve(GatedDatabase& gatedDatabase, Defer& defer, const std::vector<glm::dvec3>& controlPoints, bool commitClosed)
{
    nlohmann::json ptsJson = nlohmann::json::array();
    for (const glm::dvec3& pt : controlPoints)
    {
        ptsJson.push_back({ pt.x, pt.y, pt.z });
    }

    Polyglot::Node createCmd = {
        {          "type",                  "CreateCurveAsset" },
        {       "version",                                   1 },
        {     "assetGuid", CADacomb::GUID::random().toString() },
        {          "name", CurveAsset::KindToString(curveKind) },
        {     "curveKind", CurveAsset::KindToString(curveKind) },
        { "controlPoints",                             ptsJson },
        {        "closed",                        commitClosed },
        {   "interpolate",                         interpolate }
    };

    GatedDatabase* db = &gatedDatabase;
    defer.defer(
      [db, createCmd]()
      {
          nlohmann::json resJson = db->execute(createCmd).toJson();
          if (resJson.value("type", "") == "CreateCurveAsset")
          {
              db->execute({
                {       "type",                              "SelectAsset" },
                {    "version",                                          1 },
                {  "assetGuid", resJson.at("assetGuid").get<std::string>() },
                {       "mode",                                  "Replace" },
                { "subObjects",                    nlohmann::json::array() }
              });
          }
      });

    placedPoints.clear();
}

void CurveDrawController::render(GatedDatabase& gatedDatabase, Defer& defer, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!active)
    {
        return;
    }

    CurveKind              previousKind = curveKind;
    CurveDrawOverlayAction action       = overlay.render(curveKind, planeMode, planeOffset, closed, interpolate, placedPoints.size());
    if (curveKind != previousKind)
    {
        placedPoints.clear();
    }

    if (action == CurveDrawOverlayAction::Cancel)
    {
        deactivate();
        return;
    }
    if (action == CurveDrawOverlayAction::UndoPoint && !placedPoints.empty())
    {
        placedPoints.pop_back();
    }
    if (action == CurveDrawOverlayAction::Finish)
    {
        if ((curveKind == CurveKind::Polyline || curveKind == CurveKind::Spline) && placedPoints.size() >= (closed ? 3 : 2))
        {
            commitCurve(gatedDatabase, defer, placedPoints, closed);
            return;
        }
    }

    ImGuiIO&             io       = ImGui::GetIO();
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    glm::vec2            mousePos(io.MousePos.x - viewport->Pos.x, io.MousePos.y - viewport->Pos.y);

    glm::dvec3 hoverPoint(0.0);
    bool       hasHover = !io.WantCaptureMouse && intersectWorkPlane(mousePos, sceneData, hoverPoint);

    if (hasHover && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing())
    {
        if (curveKind == CurveKind::Line)
        {
            if (placedPoints.empty())
            {
                placedPoints.push_back(hoverPoint);
            }
            else if (glm::length(hoverPoint - placedPoints[0]) > 1e-6)
            {
                commitCurve(gatedDatabase, defer, { placedPoints[0], hoverPoint }, false);
                return;
            }
        }
        else if (curveKind == CurveKind::Rectangle)
        {
            if (placedPoints.empty())
            {
                placedPoints.push_back(hoverPoint);
            }
            else
            {
                glm::dvec3 origin;
                glm::dvec3 normal;
                glm::dvec3 xAxis;
                glm::dvec3 yAxis;
                getActivePlane(origin, normal, xAxis, yAxis);

                glm::dvec3 p0 = placedPoints[0];
                glm::dvec3 d  = hoverPoint - p0;
                double     w  = glm::dot(d, xAxis);
                double     h  = glm::dot(d, yAxis);
                if (std::abs(w) > 1e-6 && std::abs(h) > 1e-6)
                {
                    glm::dvec3 pX = p0 + xAxis * w;
                    glm::dvec3 pY = p0 + yAxis * h;
                    commitCurve(gatedDatabase, defer, { p0, pX, pY }, true);
                    return;
                }
            }
        }
        else if (curveKind == CurveKind::Circle)
        {
            if (placedPoints.empty())
            {
                placedPoints.push_back(hoverPoint);
            }
            else if (glm::length(hoverPoint - placedPoints[0]) > 1e-6)
            {
                glm::dvec3 origin;
                glm::dvec3 normal;
                glm::dvec3 xAxis;
                glm::dvec3 yAxis;
                getActivePlane(origin, normal, xAxis, yAxis);
                commitCurve(gatedDatabase, defer, { placedPoints[0], hoverPoint, placedPoints[0] + normal }, true);
                return;
            }
        }
        else
        {
            if (placedPoints.empty() || glm::length(hoverPoint - placedPoints.back()) > 1e-6)
            {
                placedPoints.push_back(hoverPoint);
            }
        }
    }

    drawPreview(sceneData, hasHover, hoverPoint);
}
