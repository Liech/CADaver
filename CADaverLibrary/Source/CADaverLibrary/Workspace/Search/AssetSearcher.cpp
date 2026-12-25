#include "Workspace/Search/AssetSearcher.h"

#include "Core/Database/Asset.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Core/Database/ProgressBarAsset.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

AssetSearcher::AssetSearcher(const Database& database)
  : database(database)
{
}

AssetSearcher::~AssetSearcher() {}

std::vector<SearchResult> AssetSearcher::search(const std::string& query)
{
    std::vector<SearchResult> results;
    if (query.empty())
    {
        return results;
    }

    const auto& project = database.getProject();
    const auto& assets  = project.getAssets();

    for (const auto& asset : assets)
    {
        if (!asset)
        {
            continue;
        }

        auto note = std::dynamic_pointer_cast<const TextNoteAsset>(asset);
        if (note)
        {
            if (matcher.matchesAny(query, note->getName(), note->getText()))
            {
                std::string noteTitle = "Note: " + note->getName();
                std::string noteDesc  = "Name: " + note->getName() + "\nType: " + note->getType() + "\nContent: " + note->getText();
                results.emplace_back(noteTitle, "Note", noteDesc, nullptr);
            }
            continue;
        }

        std::string summary    = buildAssetSummary(asset);
        bool        assetMatch = matcher.matchesAny(query, asset->getName() + " " + asset->getType(), summary);

        if (assetMatch)
        {
            std::string title = asset->getName() + " (" + asset->getType() + ")";
            results.emplace_back(title, "Asset", summary, nullptr);
        }
    }

    return results;
}

std::string AssetSearcher::buildAssetSummary(const std::shared_ptr<const Asset>& asset) const
{
    std::string summary = "Name: " + asset->getName() + "\nType: " + asset->getType() + "\nRevision: " + std::to_string(asset->getRevision());

    if (auto voxel1 = std::dynamic_pointer_cast<const VoxelAsset1Bit>(asset))
    {
        uint32_t dim = voxel1->getDimension();
        summary += "\nResolution: " + std::to_string(dim) + "x" + std::to_string(dim) + "x" + std::to_string(dim);
    }
    else if (auto voxel8 = std::dynamic_pointer_cast<const VoxelAsset8Bit>(asset))
    {
        uint32_t dim = voxel8->getDimension();
        summary += "\nResolution: " + std::to_string(dim) + "x" + std::to_string(dim) + "x" + std::to_string(dim);
    }

    auto tri = std::dynamic_pointer_cast<const TriangulationAsset>(asset);
    if (tri)
    {
        const auto& triangulation = tri->getTriangulation();
        size_t      triCount      = triangulation.indices.empty() ? (triangulation.vertices.size() / 3) : (triangulation.indices.size() / 3);
        summary += "\nTriangles: " + std::to_string(triCount);
    }

    auto cad = std::dynamic_pointer_cast<const CadAsset>(asset);
    if (cad)
    {
        const auto& triangulation = cad->getTriangulation();
        size_t      triCount      = triangulation.indices.empty() ? (triangulation.vertices.size() / 3) : (triangulation.indices.size() / 3);
        summary += "\nTriangles: " + std::to_string(triCount);
    }

    auto progress = std::dynamic_pointer_cast<const ProgressBarAsset>(asset);
    if (progress)
    {
        int pct = static_cast<int>(progress->getProgress() * 100.0f);
        summary += "\nTask: " + progress->getOperationName() + " (" + std::to_string(pct) + "%)";
    }

    auto note = std::dynamic_pointer_cast<const TextNoteAsset>(asset);
    if (note)
    {
        summary += "\nContent: " + note->getText();
    }

    return summary;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetSearcher/SearchEmpty")
{
    Database      database;
    AssetSearcher searcher(database);

    auto results = searcher.search("NonExistent");
    REQUIRE(results.empty());
}
#endif
