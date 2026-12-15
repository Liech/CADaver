#include "Windows/ProjectExplorer/Cards/Number/TimeNumberAssetCard.h"

#include "Execution/GatedDatabase.h"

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
    return "Animation";
}

void TimeNumberAssetCard::renderCustomBody()
{
    Polyglot::Node timeRes     = getGatedDatabase().execute({
      {    "type", "GetCurrentTime" },
      { "version",                1 }
    });
    double         currentTime = (timeRes.contains("type") && timeRes["type"].asString() == "GetCurrentTime") ? timeRes["currentTime"].asDouble() : 0.0;
    char           buf[64];
    std::snprintf(buf, sizeof(buf), "Time: %.2fs", currentTime);
    ImGui::TextDisabled("%s", buf);
}
