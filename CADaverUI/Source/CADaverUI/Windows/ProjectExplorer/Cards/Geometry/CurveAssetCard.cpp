#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"

CurveAssetCard::CurveAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

CurveAssetCard::~CurveAssetCard() {}

void CurveAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string CurveAssetCard::getIcon() const
{
    return "Default";
}
