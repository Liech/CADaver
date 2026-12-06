#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"

#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointLimitAssetCard::JointLimitAssetCard() {}

JointLimitAssetCard::~JointLimitAssetCard() {}

void JointLimitAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem& node) const
{
    if (ImGui::MenuItem("Edit Joint Limit..."))
    {
        windows.open("JointLimitEdit");
        if (auto w = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit")))
        {
            w->setTarget(node.getNode());
        }
    }
    ImGui::Separator();
}

void JointLimitAssetCard::onDoubleClick(GatedDatabase&, Windows& windows, const SceneGraphNodeItem& node) const
{
    windows.open("JointLimitEdit");
    if (auto w = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit")))
    {
        w->setTarget(node.getNode());
    }
}
