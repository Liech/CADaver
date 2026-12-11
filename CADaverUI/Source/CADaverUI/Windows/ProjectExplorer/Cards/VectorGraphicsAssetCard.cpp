#include "Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.h"

#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

VectorGraphicsAssetCard::VectorGraphicsAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

VectorGraphicsAssetCard::~VectorGraphicsAssetCard() {}

void VectorGraphicsAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&, const SceneGraphNodeItem&) const
{
    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(getId());
        }
    }

    ImGui::Separator();
}

void VectorGraphicsAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string VectorGraphicsAssetCard::getIcon() const
{
    return "VectorGraphics";
}
