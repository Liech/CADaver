#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard providing Voxel save and STL converter menu items.
class VoxelAssetCard : public AssetCard
{
  public:
    VoxelAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~VoxelAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    std::string getIcon() const override;
};
