#include "UI/Gizmo/CadExtrudeGizmoController.h"

#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "Rendering/Overlay/CadExtrudePreviewState.h"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <ImGuizmo.h>
#include <cmath>
#include <nlohmann/json.hpp>

CadExtrudeGizmoController::CadExtrudeGizmoController() {}

CadExtrudeGizmoController::~CadExtrudeGizmoController() {}

void CadExtrudeGizmoController::activate(const CADacomb::GUID& newAssetGuid, const std::set<size_t>& newFaceIndices)
{
    if (newAssetGuid.isEmpty() || newFaceIndices.empty())
    {
        return;
    }

    assetGuid   = newAssetGuid;
    faceIndices = newFaceIndices;
    distance    = 0.0;
    active      = true;
}

void CadExtrudeGizmoController::deactivate(CadExtrudePreviewState& previewState)
{
    active = false;
    faceIndices.clear();
    distance = 0.0;
    previewState.clear();
}

void CadExtrudeGizmoController::deactivate()
{
    active = false;
    faceIndices.clear();
    distance = 0.0;
}

bool CadExtrudeGizmoController::isActive() const
{
    return active;
}

void CadExtrudeGizmoController::render(FrameCommandQueue& commandQueue, const Vulcant::Toolkit::SceneData& sceneData, CadExtrudePreviewState& previewState)
{
    if (!active)
    {
        if (previewState.isActive())
        {
            previewState.clear();
        }
        return;
    }

    if (!previewState.isActive() || previewState.getAssetGuid() != assetGuid || previewState.getFaceIndices() != faceIndices)
    {
        previewState.setPreview(assetGuid, faceIndices, distance);
    }

    CadExtrudeOverlayAction action = overlay.render(faceIndices.size(), distance);
    if (action == CadExtrudeOverlayAction::Cancel)
    {
        deactivate(previewState);
        return;
    }
    if (action == CadExtrudeOverlayAction::Apply)
    {
        commitExtrusion(commandQueue);
        deactivate(previewState);
        return;
    }

    if (previewState.hasGizmoFrame())
    {
        const glm::dvec3& originWorld = previewState.getGizmoOriginWorld();
        const glm::dvec3& normalWorld = previewState.getGizmoNormalWorld();

        glm::mat4 view       = sceneData.viewMatrix;
        glm::mat4 projection = sceneData.projectionMatrix;
        if (projection[1][1] < 0.0f)
        {
            projection[1][1] = -projection[1][1];
        }

        glm::mat4            gizmoMatrix(BuildExtrudeGizmoMatrix(originWorld, normalWorld, distance));
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        float                snap[3]  = { 1.0f, 1.0f, 1.0f };

        ImGuizmo::SetOrthographic(projection[3][3] == 1.0f);
        ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
        ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, sceneData.resolution.x, sceneData.resolution.y);
        bool manipulated =
          ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), ImGuizmo::TRANSLATE_Z, ImGuizmo::LOCAL, glm::value_ptr(gizmoMatrix), nullptr, ImGui::GetIO().KeyCtrl ? snap : nullptr);

        if (ImGuizmo::IsUsing() && manipulated)
        {
            distance = ComputeDistanceFromGizmo(glm::dmat4(gizmoMatrix), originWorld, normalWorld);
        }
    }

    previewState.setDistance(distance);
}

void CadExtrudeGizmoController::commitExtrusion(FrameCommandQueue& commandQueue)
{
    if (std::abs(distance) <= 1e-6 || assetGuid.isEmpty() || faceIndices.empty())
    {
        return;
    }

    nlohmann::json indicesJson = nlohmann::json::array();
    for (size_t idx : faceIndices)
    {
        indicesJson.push_back(idx);
    }

    commandQueue.enqueue({
      {        "type",    "ExtrudeCadFaces" },
      {     "version",                    1 },
      {   "assetGuid", assetGuid.toString() },
      { "faceIndices",          indicesJson },
      {    "distance",             distance }
    });
}

glm::dmat4 CadExtrudeGizmoController::BuildExtrudeGizmoMatrix(const glm::dvec3& originWorld, const glm::dvec3& normalWorld, double distance)
{
    double     len   = glm::length(normalWorld);
    glm::dvec3 zAxis = (len > 1e-12) ? (normalWorld / len) : glm::dvec3(0.0, 0.0, 1.0);
    glm::dvec3 ref   = (std::abs(zAxis.y) < 0.9) ? glm::dvec3(0.0, 1.0, 0.0) : glm::dvec3(1.0, 0.0, 0.0);
    glm::dvec3 xAxis = glm::normalize(glm::cross(ref, zAxis));
    glm::dvec3 yAxis = glm::cross(zAxis, xAxis);

    glm::dmat4 matrix(1.0);
    matrix[0] = glm::dvec4(xAxis, 0.0);
    matrix[1] = glm::dvec4(yAxis, 0.0);
    matrix[2] = glm::dvec4(zAxis, 0.0);
    matrix[3] = glm::dvec4(originWorld + zAxis * distance, 1.0);
    return matrix;
}

double CadExtrudeGizmoController::ComputeDistanceFromGizmo(const glm::dmat4& gizmoMatrix, const glm::dvec3& originWorld, const glm::dvec3& normalWorld)
{
    double     len   = glm::length(normalWorld);
    glm::dvec3 zAxis = (len > 1e-12) ? (normalWorld / len) : glm::dvec3(0.0, 0.0, 1.0);
    glm::dvec3 pos(gizmoMatrix[3]);
    return glm::dot(pos - originWorld, zAxis);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadExtrudeGizmoController/BuildExtrudeGizmoMatrixAlignsZToNormal")
{
    glm::dvec3 origin(1.0, 2.0, 3.0);
    glm::dvec3 normal(0.0, 1.0, 0.0);
    glm::dmat4 matrix = CadExtrudeGizmoController::BuildExtrudeGizmoMatrix(origin, normal, 4.5);

    CHECK(glm::dvec3(matrix[2]).x == Catch::Approx(0.0).margin(1e-9));
    CHECK(glm::dvec3(matrix[2]).y == Catch::Approx(1.0).margin(1e-9));
    CHECK(glm::dvec3(matrix[2]).z == Catch::Approx(0.0).margin(1e-9));
    CHECK(glm::dot(glm::dvec3(matrix[0]), glm::dvec3(matrix[2])) == Catch::Approx(0.0).margin(1e-9));
    CHECK(glm::dot(glm::dvec3(matrix[1]), glm::dvec3(matrix[2])) == Catch::Approx(0.0).margin(1e-9));
    CHECK(matrix[3].x == Catch::Approx(1.0).margin(1e-9));
    CHECK(matrix[3].y == Catch::Approx(6.5).margin(1e-9));
    CHECK(matrix[3].z == Catch::Approx(3.0).margin(1e-9));
}

TEST_CASE("CadExtrudeGizmoController/ComputeDistanceFromGizmoProjectsOntoNormal")
{
    glm::dvec3 origin(2.0, 0.0, 0.0);
    glm::dvec3 normal(1.0, 0.0, 0.0);
    glm::dmat4 matrix = CadExtrudeGizmoController::BuildExtrudeGizmoMatrix(origin, normal, -3.25);

    double computed = CadExtrudeGizmoController::ComputeDistanceFromGizmo(matrix, origin, normal);
    CHECK(computed == Catch::Approx(-3.25).margin(1e-9));
}
#endif
