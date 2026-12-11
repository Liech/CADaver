#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard for VectorGraphics assets.
class VectorGraphicsAssetCard : public AssetCard
{
  public:
    VectorGraphicsAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~VectorGraphicsAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    std::string getIcon() const override;
};
