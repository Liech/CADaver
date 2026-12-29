#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// AssetCard displaying a sparkline curve preview for a GradientAsset.
class GradientAssetCard final : public AssetCard
{
  public:
    GradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~GradientAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
