#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing Voxel save and STL converter menu items.
class VoxelAssetCard : public AssetCard
{
  public:
    VoxelAssetCard();
    virtual ~VoxelAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows* windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
};
