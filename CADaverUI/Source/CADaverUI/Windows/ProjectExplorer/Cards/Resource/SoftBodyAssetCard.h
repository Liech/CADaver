#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard providing the Edit SoftBody menu item.
class SoftBodyAssetCard : public AssetCard
{
  public:
    SoftBodyAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~SoftBodyAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;
    std::string getIcon() const override;
    bool        canHide() const override;
};
