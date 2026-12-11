#include "Windows/ProjectExplorer/Cards/Resource/UVAssetCard.h"

UVAssetCard::UVAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

UVAssetCard::~UVAssetCard() {}

void UVAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string UVAssetCard::getIcon() const
{
    return "UVResource";
}
