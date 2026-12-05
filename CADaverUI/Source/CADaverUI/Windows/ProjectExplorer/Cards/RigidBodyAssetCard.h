#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing the Edit RigidBody menu item.
class RigidBodyAssetCard : public AssetCard
{
  public:
    RigidBodyAssetCard();
    virtual ~RigidBodyAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows* windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
};
