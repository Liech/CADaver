#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

class CurveSdfAssetCard final : public AssetCard
{
  public:
    CurveSdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~CurveSdfAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;

  protected:
    void renderCustomBody(const ProjectReadView& readView) override;
    void renderTooltipDetailRows(const ProjectReadView& readView) const override;
};
