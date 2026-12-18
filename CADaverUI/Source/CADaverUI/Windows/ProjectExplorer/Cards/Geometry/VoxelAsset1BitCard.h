#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Project explorer card for 1-bit binary VoxelAsset1Bit.
class VoxelAsset1BitCard : public AssetCard
{
  public:
    VoxelAsset1BitCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~VoxelAsset1BitCard();

    virtual void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    virtual void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    virtual std::string getIcon() const override;

  protected:
    virtual void renderCustomBody() override;
};
