#include "Windows/Asset/Joint/JointMotorEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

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
    CADacomb::GUID guid      = currentGuid;
    std::string    axis      = cachedAxis;
    std::string    mode      = cachedMode;
    double         targetPos = static_cast<double>(cachedTargetPosition);
    double         targetVel = static_cast<double>(cachedTargetVelocity);
    double         stiffness = static_cast<double>(cachedStiffness);
    double         damping   = static_cast<double>(cachedDamping);
    double         maxForce  = static_cast<double>(cachedMaxForce);
    defer->defer(
      [this, guid, axis, mode, targetPos, targetVel, stiffness, damping, maxForce]()
      {
          gatedDatabase->execute({
            {           "type", "UpdateJointMotor" },
            {        "version",                  1 },
            {          "asset",    guid.toString() },
            {           "axis",               axis },
            {           "mode",               mode },
            { "targetPosition",          targetPos },
            { "targetVelocity",          targetVel },
            {      "stiffness",          stiffness },
            {        "damping",            damping },
            {       "maxForce",           maxForce }
          });
      });
}

void JointMotorEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(340.0f, 300.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Joint Motor", &openState))
    {
        handleEscapeClose();

        nlohmann::json assetsJson = gatedDatabase
                                      ->execute({
                                        {    "type", "GetAssets" },
                                        { "version",           1 }
        })
                                      .toJson();
        if (assetsJson.at("type").get<std::string>() != "GetAssets")
        {
            ImGui::End();
            return;
        }

        std::vector<nlohmann::json> motors;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "JointMotorResource")
            {
                motors.push_back(asset);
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
            if (CADacomb::GUID(motors[i].at("assetGuid").get<std::string>()) == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = CADacomb::GUID(motors[0].at("assetGuid").get<std::string>());
            needsSync   = true;
        }

        std::string previewName = motors[static_cast<size_t>(activeIdx)].at("name").get<std::string>();
        if (previewName.empty())
        {
            previewName = "JointMotor";
        }
        if (ImGui::BeginCombo("Resource", previewName.c_str()))
        {
            for (const nlohmann::json& item : motors)
            {
                CADacomb::GUID itemGuid  = CADacomb::GUID(item.at("assetGuid").get<std::string>());
                std::string    itemName  = item.at("name").get<std::string>();
                std::string    itemLabel = (itemName.empty() ? "JointMotor" : itemName) + "##" + itemGuid.toString();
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
            nlohmann::json res = gatedDatabase
                                   ->execute({
                                     {    "type",        "GetJointMotor" },
                                     { "version",                      1 },
                                     {   "asset", currentGuid.toString() }
            })
                                   .toJson();
            if (res.at("type").get<std::string>() == "GetJointMotor")
            {
                cachedAxis           = res.at("axis").get<std::string>();
                cachedMode           = res.at("mode").get<std::string>();
                cachedTargetPosition = static_cast<float>(res.at("targetPosition").get<double>());
                cachedTargetVelocity = static_cast<float>(res.at("targetVelocity").get<double>());
                cachedStiffness      = static_cast<float>(res.at("stiffness").get<double>());
                cachedDamping        = static_cast<float>(res.at("damping").get<double>());
                cachedMaxForce       = static_cast<float>(res.at("maxForce").get<double>());
            }
            needsSync = false;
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
            CADacomb::GUID toDelete = currentGuid;
            defer->defer(
              [this, toDelete]()
              {
                  gatedDatabase->execute({
                    {      "type",       "RemoveAsset" },
                    {   "version",                   1 },
                    { "assetGuid", toDelete.toString() }
                  });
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
