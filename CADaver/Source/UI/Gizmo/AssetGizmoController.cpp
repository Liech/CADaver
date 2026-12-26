#include "UI/Gizmo/AssetGizmoController.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Utility/MatrixJson.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <ImGuizmo.h>
#include <nlohmann/json.hpp>

AssetGizmoController::AssetGizmoController() {}

AssetGizmoController::~AssetGizmoController() {}

void AssetGizmoController::activate(const CADacomb::GUID& guid, const glm::dvec3& hitPoint, GizmoMode mode)
{
    assetGuid       = guid;
    dragMergeGuid   = CADacomb::GUID::random();
    hitPointWorld   = hitPoint;
    active          = true;
    needsRefresh    = true;
    localHitPending = true;
    dragging        = false;
    overlay.setMode(mode);
}

void AssetGizmoController::deactivate()
{
    active   = false;
    dragging = false;
}

void AssetGizmoController::requestRefresh()
{
    needsRefresh = true;
}

bool AssetGizmoController::isActive() const
{
    return active;
}

const CADacomb::GUID& AssetGizmoController::getActiveAssetGuid() const
{
    return assetGuid;
}

void AssetGizmoController::render(GatedDatabase& gatedDatabase, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!active)
    {
        return;
    }

    if (overlay.render())
    {
        active = false;
        return;
    }

    if (!dragging && (needsRefresh || gatedDatabase.getStateRevision() != lastStateRevision || undoStack.getUndoHistory().size() != undoCount || undoStack.getRedoHistory().size() != redoCount))
    {
        refresh(gatedDatabase, undoStack);
        if (!active)
        {
            return;
        }
        if (localHitPending)
        {
            localHitPoint   = glm::dvec3(glm::inverse(assetTransform) * glm::dvec4(hitPointWorld, 1.0));
            localHitPending = false;
        }
    }

    GizmoMode mode = overlay.getMode();
    if (!dragging)
    {
        glm::dvec3 pivot = overlay.isRotatingAroundCenter() ? aabbCenter : glm::dvec3(assetTransform * glm::dvec4(localHitPoint, 1.0));
        gizmoStart       = glm::dmat4(glm::mat4(BuildGizmoMatrix(pivot, assetTransform, overlay.isLocalSpace() || mode == GizmoMode::Scale)));
        gizmoCurrent     = gizmoStart;
        assetStart       = assetTransform;
        dragMergeGuid    = CADacomb::GUID::random();
    }

    glm::mat4 view       = sceneData.viewMatrix;
    glm::mat4 projection = sceneData.projectionMatrix;
    if (projection[1][1] < 0.0f)
    {
        projection[1][1] = -projection[1][1];
    }

    ImGuizmo::OPERATION operation = ImGuizmo::TRANSLATE;
    float               snap[3]   = { 1.0f, 1.0f, 1.0f };
    if (mode == GizmoMode::Rotate)
    {
        operation = ImGuizmo::ROTATE;
        snap[0]   = 15.0f;
    }
    else if (mode == GizmoMode::Scale)
    {
        operation = ImGuizmo::SCALE;
        snap[0]   = 0.1f;
        snap[1]   = 0.1f;
        snap[2]   = 0.1f;
    }

    glm::mat4            gizmoMatrix(gizmoCurrent);
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    ImGuizmo::SetID(0);
    ImGuizmo::SetOrthographic(projection[3][3] == 1.0f);
    ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
    ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, sceneData.resolution.x, sceneData.resolution.y);
    bool manipulated = ImGuizmo::Manipulate(glm::value_ptr(view),
                                            glm::value_ptr(projection),
                                            operation,
                                            overlay.isLocalSpace() ? ImGuizmo::LOCAL : ImGuizmo::WORLD,
                                            glm::value_ptr(gizmoMatrix),
                                            nullptr,
                                            ImGui::GetIO().KeyCtrl ? snap : nullptr);

    bool       isUsing = ImGuizmo::IsUsing();
    glm::dmat4 current(gizmoMatrix);
    if (isUsing && (manipulated || current != gizmoCurrent))
    {
        gizmoCurrent             = current;
        glm::dmat4 desiredWorld  = ComposeAssetTransform(gizmoCurrent, gizmoStart, assetStart);
        glm::dmat4 desiredOffset = glm::inverse(parentPortWorldTransform) * desiredWorld;
        gatedDatabase.execute({
          {        "type",     "UpdateConnectionLocalOffset" },
          {     "version",                                 1 },
          {  "connection",   parentAttachmentGuid.toString() },
          { "localOffset", MatrixJson::toJson(desiredOffset) },
          {   "mergeGuid",          dragMergeGuid.toString() }
        });
        lastStateRevision = gatedDatabase.getStateRevision();
        recordUndoSizes(undoStack);
    }
    else if (!isUsing && dragging)
    {
        needsRefresh = true;
    }
    dragging = isUsing;
}

glm::dmat4 AssetGizmoController::BuildGizmoMatrix(const glm::dvec3& pivot, const glm::dmat4& assetTransform, bool localSpace)
{
    glm::dmat4 matrix(1.0);
    if (localSpace)
    {
        matrix[0] = glm::dvec4(glm::normalize(glm::dvec3(assetTransform[0])), 0.0);
        matrix[1] = glm::dvec4(glm::normalize(glm::dvec3(assetTransform[1])), 0.0);
        matrix[2] = glm::dvec4(glm::normalize(glm::dvec3(assetTransform[2])), 0.0);
    }
    matrix[3] = glm::dvec4(pivot, 1.0);
    return matrix;
}

glm::dmat4 AssetGizmoController::ComposeAssetTransform(const glm::dmat4& gizmoCurrent, const glm::dmat4& gizmoStart, const glm::dmat4& assetStart)
{
    return gizmoCurrent * glm::inverse(gizmoStart) * assetStart;
}

void AssetGizmoController::refresh(GatedDatabase& gatedDatabase, UndoStack& undoStack)
{
    Polyglot::Node transformResult = gatedDatabase.execute({
      {    "type",       "GetTransform" },
      { "version",                    1 },
      {    "node", assetGuid.toString() }
    });
    if (transformResult["type"].asString() != "GetTransform")
    {
        active = false;
        return;
    }
    assetTransform = MatrixJson::fromJson(transformResult["transform"].toJson());

    nlohmann::json connectionsRes = gatedDatabase
                                      .execute({
                                        {    "type", "GetNodeConnections" },
                                        { "version",                    1 },
                                        {    "node", assetGuid.toString() }
    })
                                      .toJson();
    if (connectionsRes.at("type").get<std::string>() != "GetNodeConnections")
    {
        active = false;
        return;
    }

    parentAttachmentGuid  = CADacomb::GUID();
    connectionLocalOffset = glm::dmat4(1.0);

    for (const nlohmann::json& conn : connectionsRes.at("connections"))
    {
        if (conn.at("Mode").get<std::string>() == "Attach" && conn.at("ChildNodeId").get<std::string>() == assetGuid.toString())
        {
            parentAttachmentGuid  = CADacomb::GUID(conn.at("Id").get<std::string>());
            connectionLocalOffset = MatrixJson::fromJson(conn.at("LocalOffset"));
            break;
        }
    }

    if (parentAttachmentGuid.isEmpty())
    {
        active = false;
        return;
    }

    parentPortWorldTransform = assetTransform * glm::inverse(connectionLocalOffset);

    nlohmann::json aabb = gatedDatabase
                            .execute({
                              {      "type",       "GetAssetAABB" },
                              {   "version",                    1 },
                              { "assetGuid", assetGuid.toString() }
    })
                            .toJson();
    glm::dvec3     minCorner(aabb.at("min").at(0).get<double>(), aabb.at("min").at(1).get<double>(), aabb.at("min").at(2).get<double>());
    glm::dvec3     maxCorner(aabb.at("max").at(0).get<double>(), aabb.at("max").at(1).get<double>(), aabb.at("max").at(2).get<double>());
    aabbCenter        = (minCorner + maxCorner) * 0.5;
    needsRefresh      = false;
    lastStateRevision = gatedDatabase.getStateRevision();
    recordUndoSizes(undoStack);
}

void AssetGizmoController::recordUndoSizes(UndoStack& undoStack)
{
    undoCount = undoStack.getUndoHistory().size();
    redoCount = undoStack.getRedoHistory().size();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetGizmoController/ComposeAppliesWorldDeltaToAsset")
{
    glm::dmat4 assetStart = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 0.0, 0.0));
    glm::dmat4 gizmoStart = glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 0.0, 0.0));
    glm::dmat4 current    = glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 3.0, 0.0));

    glm::dmat4 result = AssetGizmoController::ComposeAssetTransform(current, gizmoStart, assetStart);
    CHECK(result[3] == glm::dvec4(1.0, 3.0, 0.0, 1.0));
}

TEST_CASE("AssetGizmoController/BuildGizmoMatrixWorldHasIdentityBasis")
{
    glm::dmat4 asset  = glm::rotate(glm::dmat4(1.0), 1.0, glm::dvec3(0.0, 0.0, 1.0));
    glm::dmat4 matrix = AssetGizmoController::BuildGizmoMatrix(glm::dvec3(4.0, 5.0, 6.0), asset, false);
    CHECK(glm::dvec3(matrix[0]) == glm::dvec3(1.0, 0.0, 0.0));
    CHECK(matrix[3] == glm::dvec4(4.0, 5.0, 6.0, 1.0));
}
#endif
