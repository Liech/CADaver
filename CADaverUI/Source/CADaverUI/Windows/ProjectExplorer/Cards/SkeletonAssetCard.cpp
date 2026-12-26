#include "Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include <cstdio>

#include <imgui.h>
#include <nlohmann/json.hpp>

SkeletonAssetCard::SkeletonAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

SkeletonAssetCard::~SkeletonAssetCard() {}

void SkeletonAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string SkeletonAssetCard::getIcon() const
{
    return "Skeleton";
}

void SkeletonAssetCard::renderCustomBody()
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

    const Polyglot::Node& data      = details.getData();
    size_t                boneCount = data.contains("boneCount") ? data["boneCount"].asSize() : 0;
    ImGui::TextDisabled("%zu %s", boneCount, boneCount == 1 ? "bone" : "bones");
}
