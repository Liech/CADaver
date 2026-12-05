#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing the Edit SoftBody menu item.
class SoftBodyAssetCard : public AssetCard
{
  public:
    SoftBodyAssetCard();
    virtual ~SoftBodyAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
    void onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
};
