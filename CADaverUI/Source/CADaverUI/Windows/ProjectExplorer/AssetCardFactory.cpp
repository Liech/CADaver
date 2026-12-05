#include "Windows/ProjectExplorer/AssetCardFactory.h"

#include "Windows/ProjectExplorer/ProgressAssetCard.h"

AssetCardFactory::AssetCardFactory()
{
    registerCard("Progress", []() { return std::make_unique<ProgressAssetCard>(); });
}

AssetCardFactory::~AssetCardFactory() {}

void AssetCardFactory::registerCard(const std::string& assetType, std::function<std::unique_ptr<AssetCard>()> creator)
{
    creators[assetType] = std::move(creator);
    instances.erase(assetType);
}

const AssetCard& AssetCardFactory::getCard(const std::string& assetType)
{
    std::unordered_map<std::string, std::unique_ptr<AssetCard>>::const_iterator instIt = instances.find(assetType);
    if (instIt != instances.end())
    {
        return *instIt->second;
    }

    std::unordered_map<std::string, std::function<std::unique_ptr<AssetCard>()>>::const_iterator creatorIt = creators.find(assetType);
    if (creatorIt != creators.end() && creatorIt->second)
    {
        std::unique_ptr<AssetCard> created = creatorIt->second();
        if (created)
        {
            const AssetCard& ref = *created;
            instances[assetType] = std::move(created);
            return ref;
        }
    }

    return defaultCard;
}
