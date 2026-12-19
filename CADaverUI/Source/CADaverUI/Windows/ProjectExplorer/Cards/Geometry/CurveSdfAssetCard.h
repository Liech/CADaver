#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

class CurveSdfAssetCard : public AssetCard
{
  public:
    CurveSdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~CurveSdfAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;

  protected:
    void renderCustomBody() override;
    void renderTooltipDetailRows(const Polyglot::Node& details) const override;
};
