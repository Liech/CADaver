#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <cstddef>
#include <string>
#include <vector>

// AssetCard displaying a cached sparkline curve preview for a GradientAsset.
class GradientAssetCard : public AssetCard
{
  public:
    GradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~GradientAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    std::vector<float> cachedSamples;
    size_t             cachedStopCount = 0;
    size_t             cachedRevision  = 0;
    bool               hasCache        = false;
};
