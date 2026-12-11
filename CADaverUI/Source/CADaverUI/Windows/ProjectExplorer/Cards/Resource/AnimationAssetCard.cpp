#include "Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"

AnimationAssetCard::AnimationAssetCard(const CADacomb::GUID& assetGuid)
  : AssetCard(assetGuid)
{
}

AnimationAssetCard::~AnimationAssetCard() {}

void AnimationAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string AnimationAssetCard::getIcon() const
{
    return "AnimationResource";
}
