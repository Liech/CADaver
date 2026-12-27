#include "Windows/Asset/Physics/CollisionShapeEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>

CollisionShapeEditWindow::CollisionShapeEditWindow() {}

CollisionShapeEditWindow::~CollisionShapeEditWindow() {}

std::string CollisionShapeEditWindow::getType() const
{
    return "CollisionShapeEdit";
}

std::string CollisionShapeEditWindow::getDescription() const
{
    return "Window: CollisionShapeEdit\n"
           "Title: Collision Shape Editor\n"
           "Purpose: Interactive editor for creating and updating CollisionShapeResource surface friction and restitution.\n\n"
           "Dispatched Commands: CreateCollisionShape, GetCollisionShape, UpdateCollisionShape";
}

void CollisionShapeEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    if (currentAssetGuid != targetGuid)
    {
        currentAssetGuid  = targetGuid;
        cachedRevision    = std::numeric_limits<size_t>::max();
        hasUnsavedChanges = false;
        needsSync         = true;
    }
}

void CollisionShapeEditWindow::syncFromDatabase()
{
    const ProjectReadView* readView = getReadView();
    if (!readView || currentAssetGuid.isEmpty())
    {
        return;
    }

    const auto* shapeAsset = dynamic_cast<const CollisionShapeResource*>(readView->tryGetAsset(currentAssetGuid));
    if (!shapeAsset)
    {
        if (!readView->isLockedExclusive(currentAssetGuid))
        {
            currentAssetGuid = CADacomb::GUID();
            needsSync        = false;
        }
        return;
    }

    size_t rev = shapeAsset->getRevision();
    if (!needsSync && rev == cachedRevision)
    {
        return;
    }

    cachedName        = shapeAsset->getName();
    cachedRevision    = rev;
    cachedFriction    = static_cast<float>(std::max(0.0, shapeAsset->getFriction()));
    cachedRestitution = static_cast<float>(std::clamp(shapeAsset->getRestitution(), 0.0, 1.0));
    hasUnsavedChanges = false;
    needsSync         = false;
}

void CollisionShapeEditWindow::commitCollisionShape()
{
    if (currentAssetGuid.isEmpty())
    {
        return;
    }

    double frictionToSave    = std::max(0.0, static_cast<double>(cachedFriction));
    double restitutionToSave = std::clamp(static_cast<double>(cachedRestitution), 0.0, 1.0);
    hasUnsavedChanges        = false;

    enqueueCommand({
      {        "type",      "UpdateCollisionShape" },
      {     "version",                           1 },
      {   "assetGuid", currentAssetGuid.toString() },
      {    "friction",              frictionToSave },
      { "restitution",           restitutionToSave }
    });
}

void CollisionShapeEditWindow::createDefaultCollisionShape()
{
    deferCommand(
      {
        {        "type", "CreateCollisionShape" },
        {     "version",                      1 },
        {        "name",      "Collision Shape" },
        {    "friction",                    0.2 },
        { "restitution",                    0.0 }
    },
      [this](const Polyglot::Node& result)
      {
          nlohmann::json res = result.toJson();
          if (res.value("type", std::string()) == "CreateCollisionShape" && res.contains("asset"))
          {
              currentAssetGuid = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedRevision   = std::numeric_limits<size_t>::max();
              needsSync        = true;
          }
      });
}

void CollisionShapeEditWindow::render()
{
    if (!isOpen())
    {
        return;
    }

    syncFromDatabase();

    ImGui::SetNextWindowSize(ImVec2(360.0f, 190.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Collision Shape Editor"))
    {
        handleEscapeClose();

        if (currentAssetGuid.isEmpty())
        {
            ImGui::TextDisabled("No CollisionShapeResource selected.");
            if (ImGui::Button("Create New Collision Shape"))
            {
                createDefaultCollisionShape();
            }
            ImGui::End();
            return;
        }

        ImGui::Text("Asset: %s", cachedName.c_str());
        ImGui::Separator();

        if (ImGui::DragFloat("Friction", &cachedFriction, 0.01f, 0.0f, 10.0f, "%.2f"))
        {
            cachedFriction    = std::max(0.0f, cachedFriction);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitCollisionShape();
            }
        }

        if (ImGui::SliderFloat("Restitution", &cachedRestitution, 0.0f, 1.0f, "%.2f"))
        {
            cachedRestitution = std::clamp(cachedRestitution, 0.0f, 1.0f);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitCollisionShape();
            }
        }

        ImGui::Checkbox("Auto-apply", &autoApply);
        if (!autoApply)
        {
            ImGui::SameLine();
            ImGui::BeginDisabled(!hasUnsavedChanges);
            if (ImGui::Button("Apply"))
            {
                commitCollisionShape();
            }
            ImGui::EndDisabled();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CollisionShapeEditWindow/TypeAndDescription")
{
    CollisionShapeEditWindow window;
    CHECK(window.getType() == "CollisionShapeEdit");
    CHECK(window.getDescription().find("UpdateCollisionShape") != std::string::npos);
}
#endif
