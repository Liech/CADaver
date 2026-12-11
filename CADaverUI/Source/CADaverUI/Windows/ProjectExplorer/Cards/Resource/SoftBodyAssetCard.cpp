#include "Windows/ProjectExplorer/Cards/Resource/SoftBodyAssetCard.h"

#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

SoftBodyAssetCard::SoftBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

SoftBodyAssetCard::~SoftBodyAssetCard() {}

void SoftBodyAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&) const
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
