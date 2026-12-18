#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// AssetCard displaying a cached swatch preview for a ColorTableResource.
class ColorTableAssetCard : public AssetCard
{
  public:
    ColorTableAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~ColorTableAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    std::vector<uint32_t> cachedSwatches;
    size_t                cachedColorCount = 0;
    size_t                cachedRevision   = 0;
    bool                  hasCache         = false;
};
