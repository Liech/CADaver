#include "Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"
#include <cstdio>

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

    const Polyglot::Node& data         = details.getData();
    size_t                elementCount = data.contains("elementCount") ? data["elementCount"].asSize() : 0;
    bool                  hasViewBox   = data.contains("hasViewBox") ? data["hasViewBox"].asBool() : false;
    if (hasViewBox)
    {
        double vw = data.contains("viewBoxWidth") ? data["viewBoxWidth"].asDouble() : 0.0;
        double vh = data.contains("viewBoxHeight") ? data["viewBoxHeight"].asDouble() : 0.0;
        ImGui::TextDisabled("%.4g x %.4g | %zu %s", vw, vh, elementCount, elementCount == 1 ? "element" : "elements");
    }
    else
    {
        ImGui::TextDisabled("%zu %s", elementCount, elementCount == 1 ? "element" : "elements");
    }
}
