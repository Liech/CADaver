#include "Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include <cstdio>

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

    const Polyglot::Node& data       = details.getData();
    size_t                trackCount = data.contains("trackCount") ? data["trackCount"].asSize() : 0;
    double                duration   = data.contains("duration") ? data["duration"].asDouble() : 0.0;
    ImGui::TextDisabled("for %zu %s | %.2g s", trackCount, trackCount == 1 ? "bone" : "bones", duration);
}
