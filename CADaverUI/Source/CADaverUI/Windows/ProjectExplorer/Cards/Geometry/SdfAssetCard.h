#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <limits>
#include <string>

// Specialized AssetCard providing SDF edit, save, and converter menu items.
class SdfAssetCard : public AssetCard
{
  public:
    SdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~SdfAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    size_t      lastPreviewRevision = std::numeric_limits<size_t>::max();
    std::string cachedPreview;
};
