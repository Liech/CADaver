#include "Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"

#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointMotorAssetCard::JointMotorAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

JointMotorAssetCard::~JointMotorAssetCard() {}

void JointMotorAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem&) const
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

void JointMotorAssetCard::onDoubleClick(GatedDatabase&, Windows& windows, const SceneGraphNodeItem&) const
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
