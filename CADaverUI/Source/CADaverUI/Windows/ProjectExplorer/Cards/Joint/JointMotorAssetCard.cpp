#include "Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/JointMotorResource.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointMotorAssetCard::JointMotorAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void JointMotorAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* res = dynamic_cast<const JointMotorResource*>(readView.tryGetAsset(getId()));
    if (!res)
    {
        return;
    }

    std::string axis = CADacomb::Physics::toString(res->getAxis());
    std::string mode = CADacomb::Physics::toString(res->getMotor().getMode());
    if (mode == "Position")
    {
        ImGui::TextDisabled("%s | %s | %.3g", axis.c_str(), mode.c_str(), res->getMotor().getTargetPosition());
    }
    else if (mode == "Velocity")
    {
        ImGui::TextDisabled("%s | %s | %.3g", axis.c_str(), mode.c_str(), res->getMotor().getTargetVelocity());
    }
    else
    {
        ImGui::TextDisabled("%s | %s", axis.c_str(), mode.c_str());
    }
}
