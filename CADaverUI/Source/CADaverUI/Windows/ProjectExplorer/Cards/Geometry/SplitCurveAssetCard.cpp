#include "Windows/ProjectExplorer/Cards/Geometry/SplitCurveAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/SplitCurveEditWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>

SplitCurveAssetCard::SplitCurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

SplitCurveAssetCard::~SplitCurveAssetCard() {}

void SplitCurveAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Split Curve..."))
    {
        windows.open("SplitCurveEdit");
        auto editWindow = std::dynamic_pointer_cast<SplitCurveEditWindow>(windows.get("SplitCurveEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void SplitCurveAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("SplitCurveEdit");
    auto editWindow = std::dynamic_pointer_cast<SplitCurveEditWindow>(windows.get("SplitCurveEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string SplitCurveAssetCard::getIcon() const
{
    return "Curve";
}

void SplitCurveAssetCard::renderCustomBody()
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

    const Polyglot::Node& data        = details.getData();
    std::string           modeName    = data.contains("modeName") ? data["modeName"].asString() : "FixedCount";
    size_t                outputCount = data.contains("outputCurveCount") ? data["outputCurveCount"].asSize() : 0;

    if (modeName == "Distance")
    {
        double dist = data.contains("distance") ? data["distance"].asDouble() : 1.0;
        ImGui::TextDisabled("Distance (%.2f)  |  %zu curves", dist, outputCount);
    }
    else
    {
        size_t cnt = data.contains("count") ? data["count"].asSize() : 0;
        ImGui::TextDisabled("Count (%zu)  |  %zu curves", cnt, outputCount);
    }
}
