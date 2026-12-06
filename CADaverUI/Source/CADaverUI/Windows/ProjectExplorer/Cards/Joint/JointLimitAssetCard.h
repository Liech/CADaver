#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing the Edit Joint Limit menu item.
class JointLimitAssetCard : public AssetCard
{
  public:
    JointLimitAssetCard();
    virtual ~JointLimitAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
    void onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
};
