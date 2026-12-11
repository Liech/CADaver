#include "Windows/ProjectExplorer/Cards/NodeAssetCard.h"

NodeAssetCard::NodeAssetCard(const CADacomb::GUID& assetGuid)
  : AssetCard(assetGuid)
{
}

NodeAssetCard::~NodeAssetCard() {}

void NodeAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string NodeAssetCard::getIcon() const
{
    return "Default";
}
