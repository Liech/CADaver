#include "Windows/Asset/Material/MaterialEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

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
    if (!gatedDatabase || currentAssetGuid.isEmpty())
    {
        return;
    }

    Polyglot::Node infoRes = gatedDatabase->execute({
      {      "type",              "GetAssetInfo" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
    });
    if (!infoRes.contains("type") || infoRes["type"].asString() != "GetAssetInfo")
    {
        currentAssetGuid = CADacomb::GUID();
        needsSync        = false;
        return;
    }

    size_t rev = infoRes["revision"].asSize();
    if (!needsSync && rev == cachedRevision)
    {
        return;
    }

    cachedName     = infoRes["assetName"].asString();
    cachedRevision = rev;

    Polyglot::Node matRes = gatedDatabase->execute({
      {      "type",               "GetMaterial" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
    });
    if (matRes.contains("type") && matRes["type"].asString() == "GetMaterial")
    {
        const std::vector<Polyglot::Node>& col = matRes["color"].asArray();
        if (col.size() >= 3)
        {
            cachedColor = glm::vec3(col[0].asFloat(), col[1].asFloat(), col[2].asFloat());
        }
        cachedIndex       = std::clamp(matRes["index"].asInt(), 0, 255);
        hasUnsavedChanges = false;
        needsSync         = false;
    }
}

void MaterialEditWindow::commitMaterial()
{
    if (!gatedDatabase || !defer || currentAssetGuid.isEmpty())
    {
        return;
    }

    CADacomb::GUID guidToUpdate = currentAssetGuid;
    glm::vec3      colorToSave  = cachedColor;
    int            indexToSave  = std::clamp(cachedIndex, 0, 255);
    hasUnsavedChanges           = false;

    defer->defer(
      [this, guidToUpdate, colorToSave, indexToSave]()
      {
          gatedDatabase->execute({
            {      "type", "UpdateMaterial" },
            {   "version",                1 },
            { "assetGuid", guidToUpdate.toString() },
            {     "color", std::vector<Polyglot::Node>{ colorToSave.r, colorToSave.g, colorToSave.b } },
            {     "index", indexToSave }
          });
      });
}

void MaterialEditWindow::createDefaultMaterial()
{
    if (!gatedDatabase || !defer)
    {
        return;
    }

    defer->defer(
      [this]()
      {
          nlohmann::json res = gatedDatabase
                                 ->execute({
                                   {    "type", "CreateMaterial" },
                                   { "version",                1 },
                                   {    "name",       "Material" },
                                   {   "color", std::vector<Polyglot::Node>{ 0.75f, 0.78f, 0.82f } },
                                   {   "index",                1 }
          })
                                 .toJson();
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
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    syncFromDatabase();

    ImGui::SetNextWindowSize(ImVec2(360.0f, 200.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Material Editor", &openState))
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
