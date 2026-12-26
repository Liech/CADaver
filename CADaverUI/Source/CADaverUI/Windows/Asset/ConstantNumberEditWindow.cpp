#include "Windows/Asset/ConstantNumberEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

ConstantNumberEditWindow::ConstantNumberEditWindow() {}

ConstantNumberEditWindow::~ConstantNumberEditWindow() {}

std::string ConstantNumberEditWindow::getType() const
{
    return "ConstantNumberEdit";
}

std::string ConstantNumberEditWindow::getDescription() const
{
    return "Window: ConstantNumberEdit\n"
           "Title: Constant Number Editor\n"
           "Purpose: Interactive editor for creating and updating ConstantNumberAsset scalar values.\n\n"
           "Dispatched Commands: CreateConstantNumber, GetConstantNumber, UpdateConstantNumber";
}

void ConstantNumberEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    if (currentAssetGuid != targetGuid)
    {
        currentAssetGuid  = targetGuid;
        cachedRevision    = std::numeric_limits<size_t>::max();
        hasUnsavedChanges = false;
        needsSync         = true;
    }
}

void ConstantNumberEditWindow::syncFromDatabase()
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

    Polyglot::Node numRes = gatedDatabase->execute({
      {      "type",         "GetConstantNumber" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
    });
    if (numRes.contains("type") && numRes["type"].asString() == "GetConstantNumber")
    {
        cachedValue       = numRes["value"].asDouble();
        hasUnsavedChanges = false;
        needsSync         = false;
    }
}

void ConstantNumberEditWindow::commitValue()
{
    if (!gatedDatabase || !defer || currentAssetGuid.isEmpty())
    {
        return;
    }

    CADacomb::GUID guidToUpdate = currentAssetGuid;
    double         valToSave    = cachedValue;
    hasUnsavedChanges           = false;

    defer->defer(
      [this, guidToUpdate, valToSave]()
      {
          gatedDatabase->execute({
            {      "type",  "UpdateConstantNumber" },
            {   "version",                       1 },
            { "assetGuid", guidToUpdate.toString() },
            {     "value",               valToSave }
          });
      });
}

void ConstantNumberEditWindow::createDefaultNumber()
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
                                   {    "type", "CreateConstantNumber" },
                                   { "version",                      1 },
                                   {    "name",               "number" },
                                   {   "value",                    1.0 }
          })
                                 .toJson();
          if (res.value("type", std::string()) == "CreateConstantNumber" && res.contains("asset"))
          {
              currentAssetGuid = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedRevision   = std::numeric_limits<size_t>::max();
              needsSync        = true;
          }
      });
}

void ConstantNumberEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    syncFromDatabase();

    ImGui::SetNextWindowSize(ImVec2(360.0f, 170.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Constant Number Editor", &openState))
    {
        handleEscapeClose();

        if (currentAssetGuid.isEmpty())
        {
            ImGui::TextDisabled("No ConstantNumberAsset selected.");
            if (ImGui::Button("Create New Constant Number"))
            {
                createDefaultNumber();
            }
            ImGui::End();
            return;
        }

        ImGui::Text("Asset: %s", cachedName.c_str());
        ImGui::Separator();

        float floatVal = static_cast<float>(cachedValue);
        if (ImGui::DragFloat("Value", &floatVal, 0.01f, -100000.0f, 100000.0f, "%.4f"))
        {
            cachedValue       = static_cast<double>(floatVal);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitValue();
            }
        }

        ImGui::Checkbox("Auto-apply", &autoApply);
        if (!autoApply)
        {
            ImGui::SameLine();
            ImGui::BeginDisabled(!hasUnsavedChanges);
            if (ImGui::Button("Apply"))
            {
                commitValue();
            }
            ImGui::EndDisabled();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConstantNumberEditWindow/TypeAndDescription")
{
    ConstantNumberEditWindow window;
    CHECK(window.getType() == "ConstantNumberEdit");
    CHECK(window.getDescription().find("UpdateConstantNumber") != std::string::npos);
}
#endif
