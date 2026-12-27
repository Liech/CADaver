#include "Windows/Asset/Joint/JointEditWindow.h"

#include "CADacomb/Simulation/Physics/Joint/JointPreset.h"
#include "CADacomb/Simulation/Physics/Joint/JointSwingType.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointAsset.h"

#include <array>
#include <imgui.h>
#include <vector>

JointEditWindow::JointEditWindow() {}

JointEditWindow::~JointEditWindow() {}

std::string JointEditWindow::getType() const
{
    return "JointEdit";
}

std::string JointEditWindow::getDescription() const
{
    return "Window: JointEdit\nTitle: Joint\nPurpose: Dialog for viewing and editing JointAsset preset, swing type, and enabled state.\n"
           "Dispatched Commands: CreateJoint, GetJoint, UpdateJoint, RemoveAsset";
}

void JointEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentGuid = targetGuid;
    needsSync   = true;
}

void JointEditWindow::dispatchUpdate()
{
    enqueueCommand({
      {      "type",          "UpdateJoint" },
      {   "version",                      1 },
      {     "asset", currentGuid.toString() },
      {    "preset",           cachedPreset },
      { "swingType",        cachedSwingType },
      {   "enabled",          cachedEnabled }
    });
}

void JointEditWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(340.0f, 230.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Joint"))
    {
        handleEscapeClose();

        std::vector<const JointAsset*> joints;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* joint = dynamic_cast<const JointAsset*>(readView->tryGetAsset(asset->getId())))
            {
                joints.push_back(joint);
            }
        }

        if (joints.empty())
        {
            ImGui::TextDisabled("No Joint assets in project.");
            if (ImGui::Button("New Joint", ImVec2(120.0f, 0.0f)))
            {
                deferCommand(
                  {
                    {      "type", "CreateJoint" },
                    {   "version",             1 },
                    {      "name",       "Joint" },
                    {    "preset",       "Hinge" },
                    { "swingType",     "Pyramid" },
                    {    "parent",            "" }
                },
                  [this](const Polyglot::Node& result)
                  {
                      nlohmann::json res = result.toJson();
                      if (res.at("type").get<std::string>() == "CreateJoint")
                      {
                          currentGuid = CADacomb::GUID(res.at("asset").get<std::string>());
                          needsSync   = true;
                      }
                  });
            }
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < joints.size(); i++)
        {
            if (joints[i]->getId() == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = joints[0]->getId();
            needsSync   = true;
        }

        const JointAsset* activeJoint = joints[static_cast<size_t>(activeIdx)];
        std::string       previewName = activeJoint->getName();
        if (previewName.empty())
        {
            previewName = "Joint";
        }
        if (ImGui::BeginCombo("Joint", previewName.c_str()))
        {
            for (const JointAsset* item : joints)
            {
                const CADacomb::GUID& itemGuid  = item->getId();
                const std::string&    itemName  = item->getName();
                std::string           itemLabel = (itemName.empty() ? "Joint" : itemName) + "##" + itemGuid.toString();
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
            cachedPreset    = CADacomb::Physics::toString(activeJoint->getPreset());
            cachedSwingType = CADacomb::Physics::toString(activeJoint->getSwingType());
            cachedEnabled   = activeJoint->isEnabled();
            needsSync       = false;
        }

        std::array<std::string, 6> presets = { "Fixed", "Hinge", "Slider", "BallSocket", "SwingTwistCone", "Free" };
        if (ImGui::BeginCombo("Preset", cachedPreset.c_str()))
        {
            for (const std::string& p : presets)
            {
                if (ImGui::Selectable(p.c_str(), p == cachedPreset))
                {
                    cachedPreset = p;
                    if (cachedPreset == "SwingTwistCone")
                    {
                        cachedSwingType = "Cone";
                    }
                    dispatchUpdate();
                }
            }
            ImGui::EndCombo();
        }

        std::array<std::string, 2> swingTypes = { "Pyramid", "Cone" };
        if (ImGui::BeginCombo("Swing Type", cachedSwingType.c_str()))
        {
            for (const std::string& st : swingTypes)
            {
                if (ImGui::Selectable(st.c_str(), st == cachedSwingType))
                {
                    cachedSwingType = st;
                    dispatchUpdate();
                }
            }
            ImGui::EndCombo();
        }

        if (ImGui::Checkbox("Enabled", &cachedEnabled))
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

TEST_CASE("JointEditWindow/TypeAndDescription")
{
    JointEditWindow window;
    CHECK(window.getType() == "JointEdit");
    CHECK(window.getDescription().find("Window: JointEdit") != std::string::npos);
}
#endif
