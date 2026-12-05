#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing a Save menu item for exportable assets.
class SaveableAssetCard : public AssetCard
{
  public:
    SaveableAssetCard();
    virtual ~SaveableAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows* windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
};
