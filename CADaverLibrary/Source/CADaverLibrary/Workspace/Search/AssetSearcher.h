#pragma once

#include "Workspace/Search/SearchMatcher.h"
#include "Workspace/Search/Searcher.h"

#include <memory>
#include <string>

class Asset;
class Database;
class Project;

// Searcher querying project assets, metadata, geometry stats, and note attachments.
class AssetSearcher final : public Searcher
{
  public:
    explicit AssetSearcher(const Database& database);
    explicit AssetSearcher(const Project& project);
    virtual ~AssetSearcher();

    std::vector<SearchResult> search(const std::string& query) override;

  private:
    std::string buildAssetSummary(const std::shared_ptr<const Asset>& asset) const;

    SearchMatcher  matcher;
    const Project& project;
};
