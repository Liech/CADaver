#include "Windows/ProjectExplorer/Cards/Number/ConstantNumberAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/ConstantNumberEditWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>

ConstantNumberAssetCard::ConstantNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

ConstantNumberAssetCard::~ConstantNumberAssetCard() {}

void ConstantNumberAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Number..."))
    {
        windows.open("ConstantNumberEdit");
        auto editWindow = std::dynamic_pointer_cast<ConstantNumberEditWindow>(windows.get("ConstantNumberEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void ConstantNumberAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("ConstantNumberEdit");
    auto editWindow = std::dynamic_pointer_cast<ConstantNumberEditWindow>(windows.get("ConstantNumberEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string ConstantNumberAssetCard::getIcon() const
{
    return "Note";
}

void ConstantNumberAssetCard::renderCustomBody()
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
    double                val  = data.contains("value") ? data["value"].asDouble() : 0.0;
    ImGui::TextDisabled("Value: %.4f", val);
}
