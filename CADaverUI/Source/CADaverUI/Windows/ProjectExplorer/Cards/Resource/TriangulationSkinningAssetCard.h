#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard for TriangulationSkinningResource assets.
class TriangulationSkinningAssetCard final : public AssetCard
{
  public:
    TriangulationSkinningAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~TriangulationSkinningAssetCard();

    bool canHide() const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
