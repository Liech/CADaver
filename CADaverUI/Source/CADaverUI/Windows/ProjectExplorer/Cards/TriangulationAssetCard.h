#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing Triangulation save, mesh simplification, and converter menu items.
class TriangulationAssetCard : public AssetCard
{
  public:
    TriangulationAssetCard();
    virtual ~TriangulationAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows* windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
};
