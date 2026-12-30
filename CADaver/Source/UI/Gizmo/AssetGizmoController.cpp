#include "UI/Gizmo/AssetGizmoController.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Core/Utility/MatrixJson.h"
#include "Region/RegionContentResolver.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"
#include "Workspace/Selection/Picking/AssetRayPickerFactory.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <ImGuizmo.h>
#include <algorithm>
#include <nlohmann/json.hpp>

AssetGizmoController::AssetGizmoController() {}

AssetGizmoController::~AssetGizmoController() {}

void AssetGizmoController::activate(const CADacomb::GUID& guid, const glm::dvec3& hitPoint, GizmoMode mode)
{
    activate(guid, CADacomb::GUID(), hitPoint, mode);
}

void AssetGizmoController::activate(const CADacomb::GUID& guid, const CADacomb::GUID& newContextRegionGuid, const glm::dvec3& hitPoint, GizmoMode mode)
{
    assetGuid          = guid;
    contextRegionGuid  = newContextRegionGuid;
    resolvedTargetGuid = guid;
    dragMergeGuid      = CADacomb::GUID::random();
    hitPointWorld      = hitPoint;
    active             = true;
    needsRefresh       = true;
    localHitPending    = true;
    dragging           = false;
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

const CADacomb::GUID& AssetGizmoController::getActiveTransformTargetGuid() const
{
    return resolvedTargetGuid;
}

void AssetGizmoController::render(const ProjectReadView& readView, FrameCommandQueue& commandQueue, UndoStack& undoStack, const Vulcant::Toolkit::SceneData& sceneData)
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

    if (!dragging && (needsRefresh || readView.getStateRevision() != lastStateRevision || undoStack.getUndoHistory().size() != undoCount || undoStack.getRedoHistory().size() != redoCount))
    {
        refresh(readView, undoStack);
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
        commandQueue.enqueue({
          {        "type",     "UpdateConnectionLocalOffset" },
          {     "version",                                 1 },
          {  "connection",   parentAttachmentGuid.toString() },
          { "localOffset", MatrixJson::toJson(desiredOffset) },
          {   "mergeGuid",          dragMergeGuid.toString() }
        });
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

void AssetGizmoController::refresh(const ProjectReadView& readView, UndoStack& undoStack)
{
    const Asset* asset = readView.tryGetAsset(assetGuid);
    if (!asset)
    {
        if (!readView.isLockedExclusive(assetGuid))
        {
            active = false;
        }
        return;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = readView.getProject().getSceneGraph().lock();
    if (!graph)
    {
        active = false;
        return;
    }

    bool isDirectlyLinkedInContext = false;
    if (!contextRegionGuid.isEmpty())
    {
        if (const Asset* contextRegion = readView.tryGetAsset(contextRegionGuid))
        {
            std::vector<CADacomb::GUID> linkedIds = RegionContentResolver::getLinkedContentIds(*graph, *contextRegion);
            isDirectlyLinkedInContext             = std::find(linkedIds.begin(), linkedIds.end(), assetGuid) != linkedIds.end();
        }
    }

    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttachment = graph->getParentAttachment(assetGuid).lock();
    if (!parentAttachment || isDirectlyLinkedInContext)
    {
        CADacomb::GUID effectiveRegionId = contextRegionGuid;
        if (effectiveRegionId.isEmpty())
        {
            std::vector<CADacomb::GUID> hosts = RegionContentResolver::getHostRegionIds(readView.getProject(), assetGuid);
            if (!hosts.empty())
            {
                effectiveRegionId = hosts.front();
            }
        }

        const Asset*                                                regionAsset      = effectiveRegionId.isEmpty() ? nullptr : readView.tryGetAsset(effectiveRegionId);
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> regionAttachment = regionAsset ? graph->getParentAttachment(effectiveRegionId).lock() : nullptr;
        if (!regionAsset || !regionAttachment)
        {
            active = false;
            return;
        }

        resolvedTargetGuid       = effectiveRegionId;
        contextFrameTransform    = glm::dmat4(1.0);
        assetTransform           = regionAsset->getWorldTransform();
        parentAttachmentGuid     = regionAttachment->getId();
        connectionLocalOffset    = regionAttachment->getLocalOffset();
        parentPortWorldTransform = assetTransform * glm::inverse(connectionLocalOffset);

        CADacomb::AABB3       worldBounds;
        AssetRayPickerFactory pickerFactory;
        auto                  picker = pickerFactory.create(regionAsset->getType());
        if (picker)
        {
            picker->setProject(&readView.getProject());
            CADacomb::AABB3 localBounds = picker->getAABB(*regionAsset);
            if (localBounds.getMin().x <= localBounds.getMax().x)
            {
                worldBounds = localBounds.transformed(assetTransform);
            }
        }

        aabbCenter        = (worldBounds.getMin() + worldBounds.getMax()) * 0.5;
        needsRefresh      = false;
        lastStateRevision = readView.getStateRevision();
        recordUndoSizes(undoStack);
        return;
    }

    resolvedTargetGuid       = assetGuid;
    contextFrameTransform    = RegionContentResolver::resolveContentWorldFrame(readView.getProject(), assetGuid, contextRegionGuid);
    assetTransform           = contextFrameTransform * asset->getWorldTransform();
    parentAttachmentGuid     = parentAttachment->getId();
    connectionLocalOffset    = parentAttachment->getLocalOffset();
    parentPortWorldTransform = assetTransform * glm::inverse(connectionLocalOffset);

    CADacomb::AABB3       worldBounds;
    bool                  hasBounds = false;
    AssetRayPickerFactory pickerFactory;
    auto                  picker = pickerFactory.create(asset->getType());
    if (picker)
    {
        picker->setProject(&readView.getProject());
        picker->setRegion(contextRegionGuid);
        CADacomb::AABB3 localBounds = picker->getAABB(*asset);
        if (localBounds.getMin().x <= localBounds.getMax().x)
        {
            worldBounds = localBounds.transformed(assetTransform);
            hasBounds   = true;
        }
    }

    aabbCenter        = hasBounds ? (worldBounds.getMin() + worldBounds.getMax()) * 0.5 : glm::dvec3(assetTransform[3]);
    needsRefresh      = false;
    lastStateRevision = readView.getStateRevision();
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
