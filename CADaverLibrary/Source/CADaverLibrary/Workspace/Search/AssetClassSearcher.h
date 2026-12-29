#pragma once

#include "Workspace/Search/SearchMatcher.h"
#include "Workspace/Search/Searcher.h"

// Searcher querying the registered asset classes (types) by name and description.
class AssetClassSearcher final : public Searcher
{
  public:
    AssetClassSearcher();
    virtual ~AssetClassSearcher();

    std::vector<SearchResult> search(const std::string& query) override;

  private:
    SearchMatcher matcher;
};