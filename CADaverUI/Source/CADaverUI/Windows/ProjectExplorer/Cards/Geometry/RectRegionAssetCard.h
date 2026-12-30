#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// AssetCard displaying local 2D rectangle dimensions for a RectRegionAsset.
class RectRegionAssetCard final : public AssetCard
{
  public:
    RectRegionAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~RectRegionAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
