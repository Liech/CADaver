#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"

CurveAssetCard::CurveAssetCard(const CADacomb::GUID& assetGuid)
  : AssetCard(assetGuid)
{
}

CurveAssetCard::~CurveAssetCard() {}

void CurveAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string CurveAssetCard::getIcon() const
{
    return "Default";
}
