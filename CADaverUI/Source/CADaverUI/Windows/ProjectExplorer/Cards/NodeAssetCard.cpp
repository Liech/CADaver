#include "Windows/ProjectExplorer/Cards/NodeAssetCard.h"

NodeAssetCard::NodeAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

NodeAssetCard::~NodeAssetCard() {}

void NodeAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string NodeAssetCard::getIcon() const
{
    return "Default";
}
