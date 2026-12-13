#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <string>

// AssetCard displaying a compact swatch preview for a ColorTableResource.
class ColorTableAssetCard : public AssetCard
{
  public:
    ColorTableAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~ColorTableAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;
};
