#include "Workspace/Search/AssetClassSearcher.h"

#include "Core/Database/Asset.h"
#include "Core/Database/CadaverAssetFactory.h"

AssetClassSearcher::AssetClassSearcher() {}

AssetClassSearcher::~AssetClassSearcher() {}

std::vector<SearchResult> AssetClassSearcher::search(const std::string& query)
{
    std::vector<SearchResult> results;
    if (query.empty())
    {
        return results;
    }

    CadaverAssetFactory::registerAssets();
    CADacomb::Scene::AssetFactory& factory = CADacomb::Scene::AssetFactory::instance();
    for (const std::string& type : factory.getRegisteredTypes())
    {
        auto asset        = factory.create(type);
        auto cadaverAsset = dynamic_cast<const Asset*>(asset.get());
        if (!cadaverAsset)
        {
            continue;
        }

        const std::string description = cadaverAsset->getDescription();
        if (matcher.matchesAny(query, type, description))
        {
            results.emplace_back(type, "AssetClass", description, nullptr);
        }
    }

    return results;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetClassSearcher/SearchMatching")
{
    AssetClassSearcher searcher;

    REQUIRE(searcher.search("").empty());
    REQUIRE(searcher.search("NonExistentAssetClassXyz").empty());

    auto results = searcher.search("Voxel1Bit");
    REQUIRE(!results.empty());
    REQUIRE(results[0].getCategory() == "AssetClass");
}
#endif