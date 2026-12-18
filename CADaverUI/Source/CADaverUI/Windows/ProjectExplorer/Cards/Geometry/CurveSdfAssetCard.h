#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <cstddef>
#include <string>

class CurveSdfAssetCard : public AssetCard
{
  public:
    CurveSdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~CurveSdfAssetCard();

    void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;

  protected:
    void renderCustomBody() override;

  private:
    size_t      lastPreviewRevision = static_cast<size_t>(-1);
    std::string cachedPreview;
};
