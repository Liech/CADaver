#include "Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

VectorGraphicsAssetCard::VectorGraphicsAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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
    Polyglot::Node res = getGatedDatabase().execute({
      {      "type",     "GetAssetInfo" },
      {   "version",                  1 },
      { "assetGuid", getId().toString() }
    });
    if (!res.contains("type") || res["type"].asString() != "GetAssetInfo")
    {
        return;
    }

    size_t elementCount = res.contains("elementCount") ? res["elementCount"].asSize() : 0;
    bool   hasViewBox   = res.contains("hasViewBox") ? res["hasViewBox"].asBool() : false;
    if (hasViewBox)
    {
        double vw = res.contains("viewBoxWidth") ? res["viewBoxWidth"].asDouble() : 0.0;
        double vh = res.contains("viewBoxHeight") ? res["viewBoxHeight"].asDouble() : 0.0;
        ImGui::TextDisabled("%.4g x %.4g | %zu %s", vw, vh, elementCount, elementCount == 1 ? "element" : "elements");
    }
    else
    {
        ImGui::TextDisabled("%zu %s", elementCount, elementCount == 1 ? "element" : "elements");
    }
}
