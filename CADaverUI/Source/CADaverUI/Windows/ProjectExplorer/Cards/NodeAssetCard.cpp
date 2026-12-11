#include "Windows/ProjectExplorer/Cards/NodeAssetCard.h"

NodeAssetCard::NodeAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

NodeAssetCard::~NodeAssetCard() {}

void NodeAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string NodeAssetCard::getIcon() const
{
    return "Default";
}
