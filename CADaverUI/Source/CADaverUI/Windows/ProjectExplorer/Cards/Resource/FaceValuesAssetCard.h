#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard providing clustering-to-CAD and split-clusters actions for linked FaceValuesResource nodes.
class FaceValuesAssetCard final : public AssetCard
{
  public:
    FaceValuesAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~FaceValuesAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
