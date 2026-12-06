#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"

#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

JointBreakAssetCard::JointBreakAssetCard() {}

JointBreakAssetCard::~JointBreakAssetCard() {}

void JointBreakAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem& node) const
{
    if (ImGui::MenuItem("Edit Joint Break..."))
    {
        windows.open("JointBreakEdit");
        if (auto w = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit")))
        {
            w->setTarget(node.getNode());
        }
    }
    ImGui::Separator();
}

void JointBreakAssetCard::onDoubleClick(GatedDatabase&, Windows& windows, const SceneGraphNodeItem& node) const
{
    windows.open("JointBreakEdit");
    if (auto w = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit")))
    {
        w->setTarget(node.getNode());
    }
}
