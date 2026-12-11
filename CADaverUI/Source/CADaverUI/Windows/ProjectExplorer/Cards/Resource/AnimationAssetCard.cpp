#include "Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"

AnimationAssetCard::AnimationAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

AnimationAssetCard::~AnimationAssetCard() {}

void AnimationAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string AnimationAssetCard::getIcon() const
{
    return "AnimationResource";
}
