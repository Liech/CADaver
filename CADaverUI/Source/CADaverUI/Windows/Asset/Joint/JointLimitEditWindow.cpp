#include "Windows/Asset/Joint/JointLimitEditWindow.h"

#include "CADacomb/Simulation/Physics/Joint/JointAxis.h"
#include "CADacomb/Simulation/Physics/Joint/JointDofMode.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointLimitResource.h"

#include <array>
#include <imgui.h>
#include <vector>

JointLimitEditWindow::JointLimitEditWindow() {}

JointLimitEditWindow::~JointLimitEditWindow() {}

std::string JointLimitEditWindow::getType() const
{
    return "JointLimitEdit";
}

std::string JointLimitEditWindow::getDescription() const
{
    return "Window: JointLimitEdit\nTitle: Joint Limit\nPurpose: Dialog for editing per-axis hard/soft limits and friction on a JointLimitResource.\n"
           "Dispatched Commands: CreateJointLimit, GetJointLimit, UpdateJointLimit, RemoveAsset";
}

void JointLimitEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentGuid = targetGuid;
    needsSync   = true;
}

void JointLimitEditWindow::dispatchUpdate()
{
    enqueueCommand({
      {          "type",                       "UpdateJointLimit" },
      {       "version",                                        1 },
      {         "asset",                   currentGuid.toString() },
      {          "axis",                               cachedAxis },
      {      "hardMode",                           cachedHardMode },
      {       "hardMin",       static_cast<double>(cachedHardMin) },
      {       "hardMax",       static_cast<double>(cachedHardMax) },
      {   "softEnabled",                        cachedSoftEnabled },
      {       "softMin",       static_cast<double>(cachedSoftMin) },
      {       "softMax",       static_cast<double>(cachedSoftMax) },
      { "softStiffness", static_cast<double>(cachedSoftStiffness) },
      {   "softDamping",   static_cast<double>(cachedSoftDamping) },
      {      "friction",      static_cast<double>(cachedFriction) }
    });
}

void JointLimitEditWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(360.0f, 360.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Joint Limit"))
    {
        handleEscapeClose();

        std::vector<const JointLimitResource*> limits;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* res = dynamic_cast<const JointLimitResource*>(readView->tryGetAsset(asset->getId())))
            {
                limits.push_back(res);
            }
        }

        if (limits.empty())
        {
            ImGui::TextDisabled("No JointLimit resources in project.");
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < limits.size(); i++)
        {
            if (limits[i]->getId() == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = limits[0]->getId();
            needsSync   = true;
        }

        const JointLimitResource* activeLimit = limits[static_cast<size_t>(activeIdx)];
        std::string               previewName = activeLimit->getName();
        if (previewName.empty())
        {
            previewName = "JointLimit";
        }
        if (ImGui::BeginCombo("Resource", previewName.c_str()))
        {
            for (const JointLimitResource* item : limits)
            {
                const CADacomb::GUID& itemGuid  = item->getId();
                const std::string&    itemName  = item->getName();
                std::string           itemLabel = (itemName.empty() ? "JointLimit" : itemName) + "##" + itemGuid.toString();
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
            cachedAxis          = CADacomb::Physics::toString(activeLimit->getAxis());
            cachedHardMode      = CADacomb::Physics::toString(activeLimit->getHardLimit().getMode());
            cachedHardMin       = static_cast<float>(activeLimit->getHardLimit().getMin());
            cachedHardMax       = static_cast<float>(activeLimit->getHardLimit().getMax());
            cachedSoftEnabled   = activeLimit->getSoftLimit().isEnabled();
            cachedSoftMin       = static_cast<float>(activeLimit->getSoftLimit().getMin());
            cachedSoftMax       = static_cast<float>(activeLimit->getSoftLimit().getMax());
            cachedSoftStiffness = static_cast<float>(activeLimit->getSoftLimit().getStiffness());
            cachedSoftDamping   = static_cast<float>(activeLimit->getSoftLimit().getDamping());
            cachedFriction      = static_cast<float>(activeLimit->getFriction());
            needsSync           = false;
        }

        bool                       changed = false;
        std::array<std::string, 6> axes    = { "LinearX", "LinearY", "LinearZ", "AngularX", "AngularY", "AngularZ" };
        if (ImGui::BeginCombo("Axis", cachedAxis.c_str()))
        {
            for (const std::string& a : axes)
            {
                if (ImGui::Selectable(a.c_str(), a == cachedAxis))
                {
                    cachedAxis = a;
                    changed    = true;
                }
            }
            ImGui::EndCombo();
        }

        std::array<std::string, 3> modes = { "Free", "Locked", "Limited" };
        if (ImGui::BeginCombo("Hard Mode", cachedHardMode.c_str()))
        {
            for (const std::string& m : modes)
            {
                if (ImGui::Selectable(m.c_str(), m == cachedHardMode))
                {
                    cachedHardMode = m;
                    changed        = true;
                }
            }
            ImGui::EndCombo();
        }

        if (cachedHardMode == "Limited")
        {
            changed |= ImGui::DragFloat("Hard Min", &cachedHardMin, 0.05f);
            changed |= ImGui::DragFloat("Hard Max", &cachedHardMax, 0.05f);
        }

        ImGui::Separator();
        changed |= ImGui::Checkbox("Soft Limit Enabled", &cachedSoftEnabled);
        if (cachedSoftEnabled)
        {
            changed |= ImGui::DragFloat("Soft Min", &cachedSoftMin, 0.05f);
            changed |= ImGui::DragFloat("Soft Max", &cachedSoftMax, 0.05f);
            changed |= ImGui::DragFloat("Soft Stiffness", &cachedSoftStiffness, 1.0f, 0.0f, 100000.0f);
            changed |= ImGui::DragFloat("Soft Damping", &cachedSoftDamping, 0.5f, 0.0f, 10000.0f);
        }

        ImGui::Separator();
        changed |= ImGui::DragFloat("Friction", &cachedFriction, 0.1f, 0.0f, 10000.0f);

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

TEST_CASE("JointLimitEditWindow/TypeAndDescription")
{
    JointLimitEditWindow window;
    CHECK(window.getType() == "JointLimitEdit");
    CHECK(window.getDescription().find("Window: JointLimitEdit") != std::string::npos);
}
#endif
