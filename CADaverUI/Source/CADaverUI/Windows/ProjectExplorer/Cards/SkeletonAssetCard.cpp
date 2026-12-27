#include "Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"

#include "Animation/SkeletonAsset.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

#include <cstdio>

#include <imgui.h>
#include <nlohmann/json.hpp>

SkeletonAssetCard::SkeletonAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

SkeletonAssetCard::~SkeletonAssetCard() {}

void SkeletonAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string SkeletonAssetCard::getIcon() const
{
    return "Skeleton";
}

void SkeletonAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* skeletonAsset = dynamic_cast<const SkeletonAsset*>(readView.tryGetAsset(getId()));
    if (!skeletonAsset)
    {
        return;
    }

    size_t boneCount = skeletonAsset->getSkeleton().getJointCount();
    ImGui::TextDisabled("%zu %s", boneCount, boneCount == 1 ? "bone" : "bones");
}
