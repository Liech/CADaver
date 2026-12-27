#include "Windows/Asset/Material/MaterialEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Material/MaterialResource.h"

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <vector>

MaterialEditWindow::MaterialEditWindow() {}

MaterialEditWindow::~MaterialEditWindow() {}

std::string MaterialEditWindow::getType() const
{
    return "MaterialEdit";
}

std::string MaterialEditWindow::getDescription() const
{
    return "Window: MaterialEdit\n"
           "Title: Material Editor\n"
           "Purpose: Interactive editor for creating and updating MaterialResource display color and 8-bit table index.\n\n"
           "Dispatched Commands: CreateMaterial, GetMaterial, UpdateMaterial";
}

void MaterialEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    if (currentAssetGuid != targetGuid)
    {
        currentAssetGuid  = targetGuid;
        cachedRevision    = std::numeric_limits<size_t>::max();
        hasUnsavedChanges = false;
        needsSync         = true;
    }
}

void MaterialEditWindow::syncFromDatabase()
{
    const ProjectReadView* readView = getReadView();
    if (!readView || currentAssetGuid.isEmpty())
    {
        return;
    }

    const auto* matAsset = dynamic_cast<const MaterialResource*>(readView->tryGetAsset(currentAssetGuid));
    if (!matAsset)
    {
        if (!readView->isLockedExclusive(currentAssetGuid))
        {
            currentAssetGuid = CADacomb::GUID();
            needsSync        = false;
        }
        return;
    }

    size_t rev = matAsset->getRevision();
    if (!needsSync && rev == cachedRevision)
    {
        return;
    }

    cachedName        = matAsset->getName();
    cachedRevision    = rev;
    cachedColor       = matAsset->getColor();
    cachedIndex       = static_cast<int>(matAsset->getIndex());
    hasUnsavedChanges = false;
    needsSync         = false;
}

void MaterialEditWindow::commitMaterial()
{
    if (currentAssetGuid.isEmpty())
    {
        return;
    }

    int indexToSave   = std::clamp(cachedIndex, 0, 255);
    hasUnsavedChanges = false;
    enqueueCommand({
      {      "type",                                                           "UpdateMaterial" },
      {   "version",                                                                          1 },
      { "assetGuid",                                                currentAssetGuid.toString() },
      {     "color", std::vector<Polyglot::Node>{ cachedColor.r, cachedColor.g, cachedColor.b } },
      {     "index",                                                                indexToSave }
    });
}

void MaterialEditWindow::createDefaultMaterial()
{
    deferCommand(
      {
        {    "type",                                   "CreateMaterial" },
        { "version",                                                  1 },
        {    "name",                                         "Material" },
        {   "color", std::vector<Polyglot::Node>{ 0.75f, 0.78f, 0.82f } },
        {   "index",                                                  1 }
    },
      [this](const Polyglot::Node& result)
      {
          nlohmann::json res = result.toJson();
          if (res.value("type", std::string()) == "CreateMaterial" && res.contains("asset"))
          {
              currentAssetGuid = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedRevision   = std::numeric_limits<size_t>::max();
              needsSync        = true;
          }
      });
}

void MaterialEditWindow::render()
{
    if (!isOpen())
    {
        return;
    }

    syncFromDatabase();

    ImGui::SetNextWindowSize(ImVec2(360.0f, 200.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Material Editor"))
    {
        handleEscapeClose();

        if (currentAssetGuid.isEmpty())
        {
            ImGui::TextDisabled("No MaterialResource selected.");
            if (ImGui::Button("Create New Material"))
            {
                createDefaultMaterial();
            }
            ImGui::End();
            return;
        }

        ImGui::Text("Asset: %s", cachedName.c_str());
        ImGui::Separator();

        float col[3] = { cachedColor.r, cachedColor.g, cachedColor.b };
        if (ImGui::ColorEdit3("Color", col))
        {
            cachedColor       = glm::vec3(col[0], col[1], col[2]);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitMaterial();
            }
        }

        if (ImGui::InputInt("Table Index", &cachedIndex))
        {
            cachedIndex       = std::clamp(cachedIndex, 0, 255);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitMaterial();
            }
        }

        ImGui::Checkbox("Auto-apply", &autoApply);
        if (!autoApply)
        {
            ImGui::SameLine();
            ImGui::BeginDisabled(!hasUnsavedChanges);
            if (ImGui::Button("Apply"))
            {
                commitMaterial();
            }
            ImGui::EndDisabled();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("MaterialEditWindow/TypeAndDescription")
{
    MaterialEditWindow window;
    CHECK(window.getType() == "MaterialEdit");
    CHECK(window.getDescription().find("UpdateMaterial") != std::string::npos);
}
#endif
