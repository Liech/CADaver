#include "Windows/ProjectExplorer/Cards/Value/TimeNumberAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

#include <cstdio>
#include <imgui.h>

TimeNumberAssetCard::TimeNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

TimeNumberAssetCard::~TimeNumberAssetCard() {}

void TimeNumberAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string TimeNumberAssetCard::getIcon() const
{
    return "AnimationResource";
}

void TimeNumberAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Time: %.2fs", readView.getCurrentTime());
    ImGui::TextDisabled("%s", buf);
}
