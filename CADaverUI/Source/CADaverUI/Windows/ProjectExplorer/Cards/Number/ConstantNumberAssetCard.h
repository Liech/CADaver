#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <cstddef>
#include <string>

// Project Explorer card for ConstantNumberAsset showing its current scalar value.
class ConstantNumberAssetCard : public AssetCard
{
  public:
    ConstantNumberAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~ConstantNumberAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    size_t      cachedRevision = 0;
    bool        hasCache       = false;
    std::string cachedSummary;
};
