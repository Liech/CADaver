#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <string>

// Project Explorer card for TimeNumberAsset showing live scene time.
class TimeNumberAssetCard final : public AssetCard
{
  public:
    TimeNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~TimeNumberAssetCard();

    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody(const ProjectReadView& readView) override;
};
