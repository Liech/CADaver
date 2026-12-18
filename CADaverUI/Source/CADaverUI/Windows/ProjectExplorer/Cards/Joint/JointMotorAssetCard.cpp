#include "Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointMotorAssetCard::JointMotorAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

JointMotorAssetCard::~JointMotorAssetCard() {}

void JointMotorAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Joint Motor..."))
    {
        windows.open("JointMotorEdit");
        if (auto w = std::dynamic_pointer_cast<JointMotorEditWindow>(windows.get("JointMotorEdit")))
        {
            w->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void JointMotorAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("JointMotorEdit");
    if (auto w = std::dynamic_pointer_cast<JointMotorEditWindow>(windows.get("JointMotorEdit")))
    {
        w->setTarget(getId());
    }
}

std::string JointMotorAssetCard::getIcon() const
{
    return "JointMotor";
}

bool JointMotorAssetCard::canHide() const
{
    return false;
}

void JointMotorAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {    "type",    "GetJointMotor" },
                             { "version",                  1 },
                             {   "asset", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetJointMotor")
    {
        return;
    }

    std::string axis = res.value("axis", std::string());
    std::string mode = res.value("mode", std::string());
    if (mode == "Position")
    {
        double target = res.value("targetPosition", 0.0);
        ImGui::TextDisabled("%s | %s | %.3g", axis.c_str(), mode.c_str(), target);
    }
    else if (mode == "Velocity")
    {
        double target = res.value("targetVelocity", 0.0);
        ImGui::TextDisabled("%s | %s | %.3g", axis.c_str(), mode.c_str(), target);
    }
    else
    {
        ImGui::TextDisabled("%s | %s", axis.c_str(), mode.c_str());
    }
}
