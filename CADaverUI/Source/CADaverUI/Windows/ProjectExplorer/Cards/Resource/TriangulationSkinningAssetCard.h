#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard for TriangulationSkinningResource assets.
class TriangulationSkinningAssetCard : public AssetCard
{
  public:
    TriangulationSkinningAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~TriangulationSkinningAssetCard();

    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    std::string getIcon() const override;
    bool        canHide() const override;
};
