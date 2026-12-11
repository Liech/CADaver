#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard for Node assets.
class NodeAssetCard : public AssetCard
{
  public:
    NodeAssetCard(const CADacomb::GUID& assetGuid);
    virtual ~NodeAssetCard();

    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    std::string getIcon() const override;
};
