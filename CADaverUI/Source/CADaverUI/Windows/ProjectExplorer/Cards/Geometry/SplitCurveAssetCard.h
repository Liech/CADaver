#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <cstddef>
#include <string>

// AssetCard displaying cached mode and evaluated sub-curve count for a SplitCurveAsset.
class SplitCurveAssetCard : public AssetCard
{
  public:
    SplitCurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~SplitCurveAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    std::string cachedSummary;
    size_t      cachedSignature = 0;
    bool        hasCache        = false;
};
