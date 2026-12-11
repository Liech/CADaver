#include "Windows/ProjectExplorer/Cards/Resource/RigidBodyAssetCard.h"

#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

RigidBodyAssetCard::RigidBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

RigidBodyAssetCard::~RigidBodyAssetCard() {}

void RigidBodyAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows, const SceneGraphViewModel&) const
{
    if (ImGui::MenuItem("Edit RigidBody..."))
    {
        windows.open("RigidBodyEdit");
        auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }

    ImGui::Separator();
}

void RigidBodyAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("RigidBodyEdit");
    auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string RigidBodyAssetCard::getIcon() const
{
    return "RigidBodyResource";
}

bool RigidBodyAssetCard::canHide() const
{
    return false;
}
