#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Project explorer card for 1-bit binary Voxel1BitResource.
class VoxelAsset1BitCard final : public AssetCard
{
  public:
    VoxelAsset1BitCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~VoxelAsset1BitCard();

    virtual void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    virtual void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    virtual std::string getIcon() const override;

  protected:
    virtual void renderCustomBody(const ProjectReadView& readView) override;
};
