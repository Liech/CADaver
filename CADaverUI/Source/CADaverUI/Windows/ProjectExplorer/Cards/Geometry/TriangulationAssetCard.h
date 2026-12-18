#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard providing Triangulation save, mesh simplification, and converter menu items.
class TriangulationAssetCard : public AssetCard
{
  public:
    TriangulationAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~TriangulationAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;
};
