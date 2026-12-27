#include "Windows/ProjectExplorer/Cards/Geometry/SplitCurveAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Curve/SplitCurveAsset.h"
#include "Windows/Asset/SplitCurveEditWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>

SplitCurveAssetCard::SplitCurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void SplitCurveAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* splitCurve = dynamic_cast<const SplitCurveAsset*>(readView.tryGetAsset(getId()));
    if (!splitCurve)
    {
        return;
    }

    std::string modeName    = SplitCurveAsset::modeToString(splitCurve->getSplitMode());
    size_t      outputCount = splitCurve->evaluateCurves(readView.getProject()).size();

    if (modeName == "Distance")
    {
        ImGui::TextDisabled("Distance (%.2f)  |  %zu curves", splitCurve->getDistance(), outputCount);
    }
    else
    {
        ImGui::TextDisabled("Count (%zu)  |  %zu curves", splitCurve->getCount(), outputCount);
    }
}
