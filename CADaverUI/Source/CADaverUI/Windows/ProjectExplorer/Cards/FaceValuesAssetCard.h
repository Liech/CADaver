#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

// Specialized AssetCard providing clustering-to-CAD and split-clusters actions for linked FaceValuesResource nodes.
class FaceValuesAssetCard : public AssetCard
{
  public:
    FaceValuesAssetCard();
    virtual ~FaceValuesAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
};
