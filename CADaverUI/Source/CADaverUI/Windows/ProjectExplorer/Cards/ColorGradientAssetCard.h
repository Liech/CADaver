#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// AssetCard displaying a cached color ramp bar preview for a ColorGradientAsset.
class ColorGradientAssetCard : public AssetCard
{
  public:
    ColorGradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~ColorGradientAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    std::vector<uint32_t> cachedColors;
    size_t                cachedStopCount = 0;
    size_t                cachedRevision  = 0;
    bool                  hasCache        = false;
};
