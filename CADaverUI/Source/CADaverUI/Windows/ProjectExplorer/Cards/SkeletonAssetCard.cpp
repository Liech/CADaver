#include "Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"

SkeletonAssetCard::SkeletonAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

SkeletonAssetCard::~SkeletonAssetCard() {}

void SkeletonAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string SkeletonAssetCard::getIcon() const
{
    return "Skeleton";
}
