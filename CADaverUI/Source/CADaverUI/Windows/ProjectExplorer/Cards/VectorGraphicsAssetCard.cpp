#include "Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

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

void VectorGraphicsAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {      "type",     "GetAssetInfo" },
                             {   "version",                  1 },
                             { "assetGuid", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetAssetInfo")
    {
        return;
    }

    size_t elementCount = res.value("elementCount", static_cast<size_t>(0));
    bool   hasViewBox   = res.value("hasViewBox", false);
    if (hasViewBox)
    {
        double vw = res.value("viewBoxWidth", 0.0);
        double vh = res.value("viewBoxHeight", 0.0);
        ImGui::TextDisabled("%.4g x %.4g | %zu %s", vw, vh, elementCount, elementCount == 1 ? "element" : "elements");
    }
    else
    {
        ImGui::TextDisabled("%zu %s", elementCount, elementCount == 1 ? "element" : "elements");
    }
}
