#include "Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"

SkeletonAssetCard::SkeletonAssetCard(const CADacomb::GUID& assetGuid)
  : AssetCard(assetGuid)
{
}

SkeletonAssetCard::~SkeletonAssetCard() {}

void SkeletonAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string SkeletonAssetCard::getIcon() const
{
    return "Skeleton";
}
