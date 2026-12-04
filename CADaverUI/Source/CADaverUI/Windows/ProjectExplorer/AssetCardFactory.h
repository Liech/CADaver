#pragma once

#include "Windows/ProjectExplorer/AssetCard.h"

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

    void             registerCard(const std::string& assetType, std::function<std::unique_ptr<AssetCard>()> creator);
    const AssetCard& getCard(const std::string& assetType);

  private:
    std::unordered_map<std::string, std::function<std::unique_ptr<AssetCard>()>> creators;
    std::unordered_map<std::string, std::unique_ptr<AssetCard>>                  instances;
    AssetCard                                                                    defaultCard;
};
