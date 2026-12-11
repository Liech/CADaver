#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard for Skeleton assets.
class SkeletonAssetCard : public AssetCard
{
  public:
    SkeletonAssetCard(const CADacomb::GUID& assetGuid);
    virtual ~SkeletonAssetCard();

    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    std::string getIcon() const override;
};
