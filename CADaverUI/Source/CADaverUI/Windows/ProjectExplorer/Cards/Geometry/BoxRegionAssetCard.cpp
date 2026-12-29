#include "Windows/ProjectExplorer/Cards/Geometry/BoxRegionAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Region/BoxRegionAsset.h"
#include "Windows/Asset/Specialized/BoxRegionEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

BoxRegionAssetCard::BoxRegionAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

BoxRegionAssetCard::~BoxRegionAssetCard() {}

void BoxRegionAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Box Region..."))
    {
        windows.open("BoxRegionEdit");
        auto editWindow = std::dynamic_pointer_cast<BoxRegionEditWindow>(windows.get("BoxRegionEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void BoxRegionAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("BoxRegionEdit");
    auto editWindow = std::dynamic_pointer_cast<BoxRegionEditWindow>(windows.get("BoxRegionEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string BoxRegionAssetCard::getIcon() const
{
    return "BoxRegion";
}

void BoxRegionAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* boxAsset = dynamic_cast<const BoxRegionAsset*>(readView.tryGetAsset(getId()));
    if (!boxAsset)
    {
        return;
    }

    glm::dvec3 size = boxAsset->getBounds().getSize();
    ImGui::TextDisabled("%.2f x %.2f x %.2f", size.x, size.y, size.z);
}
