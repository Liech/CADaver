#include "Windows/ProjectExplorer/Cards/SaveableAssetCard.h"

#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

SaveableAssetCard::SaveableAssetCard() {}

SaveableAssetCard::~SaveableAssetCard() {}

void SaveableAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem& node) const
{
    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(node.getNode());
        }
    }

    ImGui::Separator();
}
