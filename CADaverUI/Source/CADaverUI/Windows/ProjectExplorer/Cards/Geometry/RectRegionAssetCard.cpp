#include "Windows/ProjectExplorer/Cards/Geometry/RectRegionAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Windows/Asset/Specialized/RectRegionEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

RectRegionAssetCard::RectRegionAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

RectRegionAssetCard::~RectRegionAssetCard() {}

void RectRegionAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Rect Region..."))
    {
        windows.open("RectRegionEdit");
        auto editWindow = std::dynamic_pointer_cast<RectRegionEditWindow>(windows.get("RectRegionEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void RectRegionAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("RectRegionEdit");
    auto editWindow = std::dynamic_pointer_cast<RectRegionEditWindow>(windows.get("RectRegionEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string RectRegionAssetCard::getIcon() const
{
    return "RectRegion";
}

void RectRegionAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* rectAsset = dynamic_cast<const RectRegionAsset*>(readView.tryGetAsset(getId()));
    if (!rectAsset)
    {
        return;
    }

    glm::dvec2 size = rectAsset->getBounds().getSize();
    ImGui::TextDisabled("%.2f x %.2f", size.x, size.y);
}
