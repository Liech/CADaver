#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Project explorer card for 8-bit indexed Voxel8BitResource.
class VoxelAsset8BitCard final : public AssetCard
{
  public:
    VoxelAsset8BitCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~VoxelAsset8BitCard();

    virtual void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    virtual void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    virtual std::string getIcon() const override;

  protected:
    virtual void renderCustomBody(const ProjectReadView& readView) override;
};
