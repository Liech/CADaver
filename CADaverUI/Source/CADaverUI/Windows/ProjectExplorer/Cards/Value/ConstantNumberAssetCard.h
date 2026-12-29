#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Project Explorer card for ConstantNumberAsset showing its current scalar value.
class ConstantNumberAssetCard final : public AssetCard
{
  public:
    ConstantNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~ConstantNumberAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
