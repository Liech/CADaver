#pragma once

#include "Workspace/Search/SearchMatcher.h"
#include "Workspace/Search/Searcher.h"

class Windows;

// Searcher querying preference tabs and their settings descriptions.
class PreferenceTabSearcher final : public Searcher
{
  public:
    explicit PreferenceTabSearcher(Windows& windows);
    virtual ~PreferenceTabSearcher();

    std::vector<SearchResult> search(const std::string& query) override;

  private:
    SearchMatcher matcher;
    Windows&      windows;
};
