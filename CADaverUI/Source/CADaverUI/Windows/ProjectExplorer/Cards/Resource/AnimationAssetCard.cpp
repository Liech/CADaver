#include "Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"

#include "Execution/GatedDatabase.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

AnimationAssetCard::AnimationAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

AnimationAssetCard::~AnimationAssetCard() {}

void AnimationAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string AnimationAssetCard::getIcon() const
{
    return "AnimationResource";
}

void AnimationAssetCard::renderCustomBody()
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

    size_t trackCount = res.value("trackCount", static_cast<size_t>(0));
    double duration   = res.value("duration", 0.0);
    ImGui::TextDisabled("for %zu %s | %.2g s", trackCount, trackCount == 1 ? "bone" : "bones", duration);
}
