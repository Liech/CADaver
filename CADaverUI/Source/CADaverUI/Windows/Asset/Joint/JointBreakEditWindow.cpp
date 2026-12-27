#include "Windows/Asset/Joint/JointBreakEditWindow.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointBreakResource.h"

#include <imgui.h>
#include <vector>

JointBreakEditWindow::JointBreakEditWindow() {}

JointBreakEditWindow::~JointBreakEditWindow() {}

std::string JointBreakEditWindow::getType() const
{
    return "JointBreakEdit";
}

std::string JointBreakEditWindow::getDescription() const
{
    return "Window: JointBreakEdit\nTitle: Joint Break\nPurpose: Dialog for editing break force and torque thresholds on a JointBreakResource.\n"
           "Dispatched Commands: CreateJointBreak, GetJointBreak, UpdateJointBreak, RemoveAsset";
}

void JointBreakEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentGuid = targetGuid;
    needsSync   = true;
}

void JointBreakEditWindow::dispatchUpdate()
{
    enqueueCommand({
      {      "type",                   "UpdateJointBreak" },
      {   "version",                                    1 },
      {     "asset",               currentGuid.toString() },
      {   "enabled",                        cachedEnabled },
      {  "maxForce",  static_cast<double>(cachedMaxForce) },
      { "maxTorque", static_cast<double>(cachedMaxTorque) }
    });
}

void JointBreakEditWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(320.0f, 220.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Joint Break"))
    {
        handleEscapeClose();

        std::vector<const JointBreakResource*> breaks;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* res = dynamic_cast<const JointBreakResource*>(readView->tryGetAsset(asset->getId())))
            {
                breaks.push_back(res);
            }
        }

        if (breaks.empty())
        {
            ImGui::TextDisabled("No JointBreak resources in project.");
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < breaks.size(); i++)
        {
            if (breaks[i]->getId() == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = breaks[0]->getId();
            needsSync   = true;
        }

        const JointBreakResource* activeBreak = breaks[static_cast<size_t>(activeIdx)];
        std::string               previewName = activeBreak->getName();
        if (previewName.empty())
        {
            previewName = "JointBreak";
        }
        if (ImGui::BeginCombo("Resource", previewName.c_str()))
        {
            for (const JointBreakResource* item : breaks)
            {
                const CADacomb::GUID& itemGuid  = item->getId();
                const std::string&    itemName  = item->getName();
                std::string           itemLabel = (itemName.empty() ? "JointBreak" : itemName) + "##" + itemGuid.toString();
                if (ImGui::Selectable(itemLabel.c_str(), itemGuid == currentGuid))
                {
                    currentGuid = itemGuid;
                    needsSync   = true;
                }
            }
            ImGui::EndCombo();
        }

        if (needsSync)
        {
            const CADacomb::Physics::JointBreakConfig& cfg = activeBreak->getBreakConfig();
            cachedEnabled                                  = cfg.isEnabled();
            cachedMaxForce                                 = static_cast<float>(cfg.getMaxForce());
            cachedMaxTorque                                = static_cast<float>(cfg.getMaxTorque());
            needsSync                                      = false;
        }

        bool changed = false;
        changed |= ImGui::Checkbox("Breakable", &cachedEnabled);
        if (cachedEnabled)
        {
            changed |= ImGui::DragFloat("Max Force (N)", &cachedMaxForce, 10.0f, 0.0f, 1000000.0f);
            changed |= ImGui::DragFloat("Max Torque (Nm)", &cachedMaxTorque, 5.0f, 0.0f, 1000000.0f);
        }

        if (changed)
        {
            dispatchUpdate();
        }

        ImGui::Separator();
        if (ImGui::Button("Remove", ImVec2(90.0f, 0.0f)))
        {
            enqueueCommand({
              {      "type",          "RemoveAsset" },
              {   "version",                      1 },
              { "assetGuid", currentGuid.toString() }
            });
            currentGuid = CADacomb::GUID();
            needsSync   = true;
        }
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

TEST_CASE("JointBreakEditWindow/TypeAndDescription")
{
    JointBreakEditWindow window;
    CHECK(window.getType() == "JointBreakEdit");
    CHECK(window.getDescription().find("Window: JointBreakEdit") != std::string::npos);
}
#endif
