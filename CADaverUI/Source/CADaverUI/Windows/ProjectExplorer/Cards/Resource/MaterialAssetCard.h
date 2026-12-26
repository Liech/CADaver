#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// AssetCard displaying a color swatch and table index for a MaterialResource.
class MaterialAssetCard : public AssetCard
{
  public:
    MaterialAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~MaterialAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;
};
