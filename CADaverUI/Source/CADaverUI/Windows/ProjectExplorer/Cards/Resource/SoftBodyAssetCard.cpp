#include "Windows/ProjectExplorer/Cards/Resource/SoftBodyAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

SoftBodyAssetCard::SoftBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

SoftBodyAssetCard::~SoftBodyAssetCard() {}

void SoftBodyAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit SoftBody..."))
    {
        windows.open("SoftBodyEdit");
        auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }

    ImGui::Separator();
}

void SoftBodyAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("SoftBodyEdit");
    auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows.get("SoftBodyEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string SoftBodyAssetCard::getIcon() const
{
    return "SoftBodyResource";
}

bool SoftBodyAssetCard::canHide() const
{
    return false;
}

void SoftBodyAssetCard::renderCustomBody()
{
    std::optional<AssetSnapshot> assetSnapshot = getSnapshot().findAsset(getId());
    if (!assetSnapshot.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnapshot->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data = details.getData();
    std::string           mode = data.contains("mode") ? data["mode"].asString() : std::string();
    double                mass = data.contains("mass") ? data["mass"].asDouble() : 0.0;
    ImGui::TextDisabled("%s | %.3g kg", mode.c_str(), mass);
}
