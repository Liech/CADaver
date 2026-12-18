#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

// Specialized AssetCard for Curve assets.
class CurveAssetCard : public AssetCard
{
  public:
    CurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~CurveAssetCard();

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    size_t      cachedRevision = 0;
    bool        hasCache       = false;
    std::string cachedSummary;
};
