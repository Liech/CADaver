#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard rendering an in-progress task progress bar and task context menu.
class ProgressAssetCard : public AssetCard
{
  public:
    ProgressAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~ProgressAssetCard();

    bool        renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    std::string getIcon() const override;
    bool        canHide() const override;

  protected:
    void renderCustomBody(GatedDatabase& gatedDatabase, const SceneGraphNodeItem& node) const override;
};
