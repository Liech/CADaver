#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard providing the Edit Joint Break menu item.
class JointBreakAssetCard final : public AssetCard
{
  public:
    JointBreakAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~JointBreakAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    bool canHide() const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
