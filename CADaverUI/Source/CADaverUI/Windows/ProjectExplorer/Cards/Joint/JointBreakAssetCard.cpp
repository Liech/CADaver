#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"

#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointBreakAssetCard::JointBreakAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

JointBreakAssetCard::~JointBreakAssetCard() {}

void JointBreakAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem&) const
{
    if (ImGui::MenuItem("Edit Joint Break..."))
    {
        windows.open("JointBreakEdit");
        if (auto w = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit")))
        {
            w->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void JointBreakAssetCard::onDoubleClick(GatedDatabase&, Windows& windows, const SceneGraphNodeItem&) const
{
    windows.open("JointBreakEdit");
    if (auto w = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit")))
    {
        w->setTarget(getId());
    }
}

std::string JointBreakAssetCard::getIcon() const
{
    return "JointBreak";
}

bool JointBreakAssetCard::canHide() const
{
    return false;
}
