#include "Windows/ProjectExplorer/Cards/Resource/SoftBodyAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/SoftBody/SoftBodyResource.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

SoftBodyAssetCard::SoftBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void SoftBodyAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* body = dynamic_cast<const SoftBodyResource*>(readView.tryGetAsset(getId()));
    if (!body)
    {
        return;
    }

    std::string mode = SoftBodyResource::modeToString(body->getMode());
    ImGui::TextDisabled("%s | %.3g kg", mode.c_str(), body->getMass());
}
