#include "Windows/Asset/SplitCurveEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Curve/SplitCurveAsset.h"

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <vector>

SplitCurveEditWindow::SplitCurveEditWindow() {}

SplitCurveEditWindow::~SplitCurveEditWindow() {}

std::string SplitCurveEditWindow::getType() const
{
    return "SplitCurveEdit";
}

std::string SplitCurveEditWindow::getDescription() const
{
    return "Window: SplitCurveEdit\n"
           "Title: Edit Split Curve\n"
           "Purpose: Interactive editor for selecting, creating, and configuring SplitCurveAsset curve partitioning (FixedCount or Distance).\n\n"
           "Parameters:\n"
           "  - Split Curve: ComboBox selecting the active SplitCurveAsset in the project\n"
           "  - Mode: FixedCount or Distance\n"
           "  - Count / Distance: Partition count or arc-length step distance\n\n"
           "Dispatched Commands: CreateSplitCurve, GetSplitCurve, UpdateSplitCurve, GetAssetInfo, GetAssets";
}

void SplitCurveEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentAssetGuid  = targetGuid;
    cachedSignature   = std::numeric_limits<size_t>::max();
    hasUnsavedChanges = false;
    needsSync         = true;
}

void SplitCurveEditWindow::syncFromDatabase()
{
    const ProjectReadView* readView = getReadView();
    if (!readView || currentAssetGuid.isEmpty())
    {
        return;
    }

    const auto* splitAsset = dynamic_cast<const SplitCurveAsset*>(readView->tryGetAsset(currentAssetGuid));
    if (!splitAsset)
    {
        return;
    }

    const Project& project          = readView->getProject();
    size_t         currentSignature = splitAsset->computeInputSignature(project);
    if (!needsSync && currentSignature == cachedSignature)
    {
        return;
    }

    cachedName                                = splitAsset->getName();
    cachedSignature                           = currentSignature;
    std::shared_ptr<const Asset> linkedSource = splitAsset->findLinkedCurveSource(project);
    linkedCurveGuid                           = linkedSource ? linkedSource->getId().toString() : std::string();
    outputCurveCount                          = splitAsset->evaluateCurves(project).size();
    cachedMode                                = splitAsset->getSplitMode();
    cachedCount                               = std::max<size_t>(splitAsset->getCount(), 1);
    cachedDistance                            = std::max(splitAsset->getDistance(), 1e-4);
    hasUnsavedChanges                         = false;
    needsSync                                 = false;
}

void SplitCurveEditWindow::commitSettings()
{
    if (currentAssetGuid.isEmpty())
    {
        return;
    }

    hasUnsavedChanges = false;
    enqueueCommand({
      {      "type",                        "UpdateSplitCurve" },
      {   "version",                                         1 },
      { "assetGuid",               currentAssetGuid.toString() },
      {      "mode", SplitCurveAsset::modeToString(cachedMode) },
      {     "count",                               cachedCount },
      {  "distance",                            cachedDistance }
    });
}

void SplitCurveEditWindow::createDefaultSplitCurve()
{
    deferCommand(
      {
        {     "type",     "CreateSplitCurve" },
        {  "version",                      1 },
        {     "name",           "SplitCurve" },
        {     "mode",           "FixedCount" },
        {    "count", static_cast<size_t>(8) },
        { "distance",                    1.0 }
    },
      [this](const Polyglot::Node& result)
      {
          nlohmann::json res = result.toJson();
          if (res.value("type", std::string()) == "CreateSplitCurve" && res.contains("asset"))
          {
              currentAssetGuid = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedSignature  = std::numeric_limits<size_t>::max();
              needsSync        = true;
          }
      });
}

void SplitCurveEditWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(430.0f, 300.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Edit Split Curve"))
    {
        handleEscapeClose();

        std::vector<const SplitCurveAsset*> splitCurves;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* sc = dynamic_cast<const SplitCurveAsset*>(readView->tryGetAsset(asset->getId())))
            {
                splitCurves.push_back(sc);
            }
        }

        if (splitCurves.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No SplitCurve assets in project.");
            ImGui::Spacing();
            if (ImGui::Button("New Split Curve", ImVec2(150.0f, 0.0f)))
            {
                createDefaultSplitCurve();
            }
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < splitCurves.size(); i++)
        {
            if (splitCurves[i]->getId() == currentAssetGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeIdx < 0)
        {
            activeIdx        = 0;
            currentAssetGuid = splitCurves[0]->getId();
            cachedSignature  = std::numeric_limits<size_t>::max();
            needsSync        = true;
        }

        const SplitCurveAsset* activeAsset = splitCurves[static_cast<size_t>(activeIdx)];
        const std::string&     activeName  = activeAsset->getName();
        std::string            previewName = activeName.empty() ? "Untitled Split Curve" : activeName;

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 105.0f);
        if (ImGui::BeginCombo("##SplitCurveSelect", previewName.c_str()))
        {
            for (const SplitCurveAsset* entry : splitCurves)
            {
                const CADacomb::GUID& guid       = entry->getId();
                const std::string&    name       = entry->getName();
                bool                  isSelected = (guid == currentAssetGuid);
                std::string           label      = (name.empty() ? "Untitled Split Curve" : name) + "##" + guid.toString();
                if (ImGui::Selectable(label.c_str(), isSelected))
                {
                    currentAssetGuid  = guid;
                    cachedSignature   = std::numeric_limits<size_t>::max();
                    hasUnsavedChanges = false;
                    needsSync         = true;
                }
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine();
        if (ImGui::Button("New", ImVec2(95.0f, 0.0f)))
        {
            createDefaultSplitCurve();
        }

        syncFromDatabase();

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        int modeIdx = static_cast<int>(cachedMode);
        ImGui::SetNextItemWidth(180.0f);
        if (ImGui::Combo("Mode", &modeIdx, "FixedCount\0Distance\0"))
        {
            cachedMode        = static_cast<CADacomb::CAD::CurveSplitMode>(modeIdx);
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitSettings();
            }
        }

        if (cachedMode == CADacomb::CAD::CurveSplitMode::FixedCount)
        {
            int countInt = static_cast<int>(cachedCount);
            ImGui::SetNextItemWidth(180.0f);
            if (ImGui::DragInt("Count", &countInt, 0.2f, 1, 256))
            {
                cachedCount       = static_cast<size_t>(std::max(countInt, 1));
                hasUnsavedChanges = true;
                if (autoApply)
                {
                    commitSettings();
                }
            }
        }
        else
        {
            float distFloat = static_cast<float>(cachedDistance);
            ImGui::SetNextItemWidth(180.0f);
            if (ImGui::DragFloat("Distance", &distFloat, 0.05f, 0.01f, 1000.0f, "%.3f"))
            {
                cachedDistance    = std::max(static_cast<double>(distFloat), 1e-4);
                hasUnsavedChanges = true;
                if (autoApply)
                {
                    commitSettings();
                }
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Text("Output Sub-Curves: %zu", outputCurveCount);
        if (linkedCurveGuid.empty())
        {
            ImGui::TextColored(ImVec4(1.0f, 0.72f, 0.25f, 1.0f), "Curve Input: (not linked)");
        }
        else
        {
            ImGui::TextDisabled("Curve Input: linked");
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Checkbox("Auto-Apply", &autoApply);
        ImGui::SameLine();

        ImGui::BeginDisabled(!hasUnsavedChanges);
        if (ImGui::Button("Apply", ImVec2(90.0f, 0.0f)))
        {
            commitSettings();
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(90.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SplitCurveEditWindow/TypeAndDescription")
{
    SplitCurveEditWindow window;
    CHECK(window.getType() == "SplitCurveEdit");
    CHECK(window.getDescription().find("Window: SplitCurveEdit") != std::string::npos);
    CHECK(window.getDescription().find("UpdateSplitCurve") != std::string::npos);
}
#endif
