#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"

#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointLimitAssetCard::JointLimitAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

JointLimitAssetCard::~JointLimitAssetCard() {}

void JointLimitAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem&) const
{
    if (ImGui::MenuItem("Edit Joint Limit..."))
    {
        windows.open("JointLimitEdit");
        if (auto w = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit")))
        {
            w->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void JointLimitAssetCard::onDoubleClick(GatedDatabase&, Windows& windows, const SceneGraphNodeItem&) const
{
    windows.open("JointLimitEdit");
    if (auto w = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit")))
    {
        w->setTarget(getId());
    }
}

std::string JointLimitAssetCard::getIcon() const
{
    return "JointLimit";
}

bool JointLimitAssetCard::canHide() const
{
    return false;
}
