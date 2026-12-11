#include "Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.h"

TriangulationSkinningAssetCard::TriangulationSkinningAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

TriangulationSkinningAssetCard::~TriangulationSkinningAssetCard() {}

void TriangulationSkinningAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string TriangulationSkinningAssetCard::getIcon() const
{
    return "TriangulationSkinningResource";
}

bool TriangulationSkinningAssetCard::canHide() const
{
    return false;
}
