#include "Windows/ProjectExplorer/Cards/Number/TimeNumberAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include <cstdio>
#include <imgui.h>

TimeNumberAssetCard::TimeNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

TimeNumberAssetCard::~TimeNumberAssetCard() {}

void TimeNumberAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string TimeNumberAssetCard::getIcon() const
{
    return "Animation";
}

void TimeNumberAssetCard::renderCustomBody()
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Time: %.2fs", getSnapshot().getCurrentTime());
    ImGui::TextDisabled("%s", buf);
}
