#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

// Factory returning specialized AssetCard widgets per asset type, falling back to the base AssetCard.
class AssetCardFactory
{
  public:
    AssetCardFactory();
    virtual ~AssetCardFactory();

    void                       registerCard(const std::string& assetType, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&)> creator);
    std::unique_ptr<AssetCard> getCard(const std::string& assetType, const CADacomb::GUID& assetGuid) const;

  private:
    std::unordered_map<std::string, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&)>> creators;
};
