#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <string>

// Project Explorer card for TimeNumberAsset showing live scene time.
class TimeNumberAssetCard : public AssetCard
{
  public:
    TimeNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~TimeNumberAssetCard();

    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;
};
