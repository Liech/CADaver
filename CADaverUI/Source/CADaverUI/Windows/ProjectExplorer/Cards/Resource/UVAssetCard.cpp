#include "Windows/ProjectExplorer/Cards/Resource/UVAssetCard.h"

UVAssetCard::UVAssetCard(const CADacomb::GUID& assetGuid)
  : AssetCard(assetGuid)
{
}

UVAssetCard::~UVAssetCard() {}

void UVAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string UVAssetCard::getIcon() const
{
    return "UVResource";
}
