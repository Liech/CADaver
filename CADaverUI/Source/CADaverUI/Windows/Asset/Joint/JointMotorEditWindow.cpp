#include "Windows/Asset/Joint/JointMotorEditWindow.h"

#include "CADacomb/Simulation/Physics/Joint/JointAxis.h"
#include "CADacomb/Simulation/Physics/Joint/JointMotorMode.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointMotorResource.h"

#include <array>
#include <imgui.h>
#include <vector>

JointMotorEditWindow::JointMotorEditWindow() {}

JointMotorEditWindow::~JointMotorEditWindow() {}

std::string JointMotorEditWindow::getType() const
{
    return "JointMotorEdit";
}

std::string JointMotorEditWindow::getDescription() const
{
    return "Window: JointMotorEdit\nTitle: Joint Motor\nPurpose: Dialog for editing per-axis actuator settings on a JointMotorResource.\n"
           "Dispatched Commands: CreateJointMotor, GetJointMotor, UpdateJointMotor, RemoveAsset";
}

void JointMotorEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentGuid = targetGuid;
    needsSync   = true;
}

void JointMotorEditWindow::dispatchUpdate()
{
    enqueueCommand({
      {           "type",                        "UpdateJointMotor" },
      {        "version",                                         1 },
      {          "asset",                    currentGuid.toString() },
      {           "axis",                                cachedAxis },
      {           "mode",                                cachedMode },
      { "targetPosition", static_cast<double>(cachedTargetPosition) },
      { "targetVelocity", static_cast<double>(cachedTargetVelocity) },
      {      "stiffness",      static_cast<double>(cachedStiffness) },
      {        "damping",        static_cast<double>(cachedDamping) },
      {       "maxForce",       static_cast<double>(cachedMaxForce) }
    });
}

void JointMotorEditWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(340.0f, 300.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Joint Motor"))
    {
        handleEscapeClose();

        std::vector<const JointMotorResource*> motors;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* res = dynamic_cast<const JointMotorResource*>(readView->tryGetAsset(asset->getId())))
            {
                motors.push_back(res);
            }
        }

        if (motors.empty())
        {
            ImGui::TextDisabled("No JointMotor resources in project.");
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < motors.size(); i++)
        {
            if (motors[i]->getId() == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = motors[0]->getId();
            needsSync   = true;
        }

        const JointMotorResource* activeMotor = motors[static_cast<size_t>(activeIdx)];
        std::string               previewName = activeMotor->getName();
        if (previewName.empty())
        {
            previewName = "JointMotor";
        }
        if (ImGui::BeginCombo("Resource", previewName.c_str()))
        {
            for (const JointMotorResource* item : motors)
            {
                const CADacomb::GUID& itemGuid  = item->getId();
                const std::string&    itemName  = item->getName();
                std::string           itemLabel = (itemName.empty() ? "JointMotor" : itemName) + "##" + itemGuid.toString();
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
            const CADacomb::Physics::JointMotor& motor = activeMotor->getMotor();
            cachedAxis                                 = CADacomb::Physics::toString(activeMotor->getAxis());
            cachedMode                                 = CADacomb::Physics::toString(motor.getMode());
            cachedTargetPosition                       = static_cast<float>(motor.getTargetPosition());
            cachedTargetVelocity                       = static_cast<float>(motor.getTargetVelocity());
            cachedStiffness                            = static_cast<float>(motor.getStiffness());
            cachedDamping                              = static_cast<float>(motor.getDamping());
            cachedMaxForce                             = static_cast<float>(motor.getMaxForce());
            needsSync                                  = false;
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

        std::array<std::string, 3> modes = { "Off", "Position", "Velocity" };
        if (ImGui::BeginCombo("Mode", cachedMode.c_str()))
        {
            for (const std::string& m : modes)
            {
                if (ImGui::Selectable(m.c_str(), m == cachedMode))
                {
                    cachedMode = m;
                    changed    = true;
                }
            }
            ImGui::EndCombo();
        }

        if (cachedMode == "Position")
        {
            changed |= ImGui::DragFloat("Target Position", &cachedTargetPosition, 0.05f);
            changed |= ImGui::DragFloat("Stiffness", &cachedStiffness, 5.0f, 0.0f, 100000.0f);
            changed |= ImGui::DragFloat("Damping", &cachedDamping, 1.0f, 0.0f, 10000.0f);
        }
        else if (cachedMode == "Velocity")
        {
            changed |= ImGui::DragFloat("Target Velocity", &cachedTargetVelocity, 0.1f);
        }
        changed |= ImGui::DragFloat("Max Force / Torque", &cachedMaxForce, 10.0f, 0.0f, 1000000.0f);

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

TEST_CASE("JointMotorEditWindow/TypeAndDescription")
{
    JointMotorEditWindow window;
    CHECK(window.getType() == "JointMotorEdit");
    CHECK(window.getDescription().find("Window: JointMotorEdit") != std::string::npos);
}
#endif
