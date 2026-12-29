#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard providing the Edit SoftBody menu item.
class SoftBodyAssetCard final : public AssetCard
{
  public:
    SoftBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~SoftBodyAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    bool canHide() const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
