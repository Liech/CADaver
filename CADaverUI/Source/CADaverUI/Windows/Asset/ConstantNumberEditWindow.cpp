#include "Windows/Asset/ConstantNumberEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Number/ConstantNumberAsset.h"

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
    const ProjectReadView* readView = getReadView();
    if (!readView || currentAssetGuid.isEmpty())
    {
        return;
    }

    const auto* numAsset = dynamic_cast<const ConstantNumberAsset*>(readView->tryGetAsset(currentAssetGuid));
    if (!numAsset)
    {
        if (!readView->isLockedExclusive(currentAssetGuid))
        {
            currentAssetGuid = CADacomb::GUID();
            needsSync        = false;
        }
        return;
    }

    size_t rev = numAsset->getRevision();
    if (!needsSync && rev == cachedRevision)
    {
        return;
    }

    cachedName        = numAsset->getName();
    cachedRevision    = rev;
    cachedValue       = numAsset->getValue();
    hasUnsavedChanges = false;
    needsSync         = false;
}

void ConstantNumberEditWindow::commitValue()
{
    if (currentAssetGuid.isEmpty())
    {
        return;
    }

    hasUnsavedChanges = false;
    enqueueCommand({
      {      "type",      "UpdateConstantNumber" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() },
      {     "value",                 cachedValue }
    });
}

void ConstantNumberEditWindow::createDefaultNumber()
{
    deferCommand(
      {
        {    "type", "CreateConstantNumber" },
        { "version",                      1 },
        {    "name",               "number" },
        {   "value",                    1.0 }
    },
      [this](const Polyglot::Node& result)
      {
          nlohmann::json res = result.toJson();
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
    if (!isOpen())
    {
        return;
    }

    syncFromDatabase();

    ImGui::SetNextWindowSize(ImVec2(360.0f, 170.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Constant Number Editor"))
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
