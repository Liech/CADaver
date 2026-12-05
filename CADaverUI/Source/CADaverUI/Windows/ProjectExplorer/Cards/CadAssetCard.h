#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing CAD save and converter menu items.
class CadAssetCard : public AssetCard
{
  public:
    CadAssetCard();
    virtual ~CadAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
};
