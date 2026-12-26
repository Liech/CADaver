#include "Windows/ProjectExplorer/Cards/Geometry/BoxRegionAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/Region/BoxRegionEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

BoxRegionAssetCard::BoxRegionAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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

void BoxRegionAssetCard::renderCustomBody()
{
    std::optional<AssetSnapshot> assetSnap = getSnapshot().findAsset(getId());
    if (!assetSnap.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data = details.getData();
    if (data.contains("size") && data["size"].isArray())
    {
        const std::vector<Polyglot::Node>& size = data["size"].asArray();
        if (size.size() >= 3)
        {
            ImGui::TextDisabled("%.2f x %.2f x %.2f", size[0].asDouble(), size[1].asDouble(), size[2].asDouble());
        }
    }
}
