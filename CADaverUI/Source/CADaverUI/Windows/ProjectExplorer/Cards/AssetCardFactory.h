#pragma once


#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace CADacomb
{
    class GUID;
}

class AssetCard;

class GatedDatabase;
class ProjectSnapshot;

// Factory returning specialized AssetCard widgets per asset type, falling back to the base AssetCard.
class AssetCardFactory
{
  public:
    AssetCardFactory();
    virtual ~AssetCardFactory();

    void                       registerCard(const std::string& assetType, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&, GatedDatabase&, const ProjectSnapshot&)> creator);
    std::unique_ptr<AssetCard> getCard(const std::string& assetType, const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) const;

  private:
    std::unordered_map<std::string, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&, GatedDatabase&, const ProjectSnapshot&)>> creators;
};
