#include "Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.h"

TriangulationSkinningAssetCard::TriangulationSkinningAssetCard(const CADacomb::GUID& assetGuid)
  : AssetCard(assetGuid)
{
}

TriangulationSkinningAssetCard::~TriangulationSkinningAssetCard() {}

void TriangulationSkinningAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string TriangulationSkinningAssetCard::getIcon() const
{
    return "TriangulationSkinningResource";
}
