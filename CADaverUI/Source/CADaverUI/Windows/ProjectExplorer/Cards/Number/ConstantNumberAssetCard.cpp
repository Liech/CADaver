#include "Windows/ProjectExplorer/Cards/Number/ConstantNumberAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include "Windows/Asset/ConstantNumberEditWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>

ConstantNumberAssetCard::ConstantNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void ConstantNumberAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* numAsset = dynamic_cast<const ConstantNumberAsset*>(readView.tryGetAsset(getId()));
    if (!numAsset)
    {
        return;
    }

    ImGui::TextDisabled("Value: %.4f", numAsset->getValue());
}
