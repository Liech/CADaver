#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// AssetCard displaying a color ramp bar preview for a ColorGradientAsset.
class ColorGradientAssetCard final : public AssetCard
{
  public:
    ColorGradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~ColorGradientAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
