#include "Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/VectorGraphics/VectorGraphicsResource.h"

#include "Windows/SaveAssetWindow.h"
#include "Windows/Windows.h"
#include <cstdio>

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

VectorGraphicsAssetCard::VectorGraphicsAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

VectorGraphicsAssetCard::~VectorGraphicsAssetCard() {}

void VectorGraphicsAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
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

void VectorGraphicsAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string VectorGraphicsAssetCard::getIcon() const
{
    return "VectorGraphics";
}

void VectorGraphicsAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* vecAsset = dynamic_cast<const VectorGraphicsResource*>(readView.tryGetAsset(getId()));
    if (!vecAsset)
    {
        return;
    }

    const CADacomb::VectorGraphics::VectorGraphics& vg           = vecAsset->getVectorGraphics();
    size_t                                          elementCount = vg.getElements().size();
    if (vg.hasViewBox())
    {
        ImGui::TextDisabled("%.4g x %.4g | %zu %s", vg.getViewBoxSize().x, vg.getViewBoxSize().y, elementCount, elementCount == 1 ? "element" : "elements");
    }
    else
    {
        ImGui::TextDisabled("%zu %s", elementCount, elementCount == 1 ? "element" : "elements");
    }
}
