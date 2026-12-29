#pragma once

#include "Workspace/Search/SearchMatcher.h"
#include "Workspace/Search/Searcher.h"

class CommandFactory;

// Searcher querying command types and descriptions from CommandFactory.
class CommandSearcher final : public Searcher
{
  public:
    explicit CommandSearcher(const CommandFactory& commandFactory);
    virtual ~CommandSearcher();

    std::vector<SearchResult> search(const std::string& query) override;

  private:
    SearchMatcher         matcher;
    const CommandFactory& commandFactory;
};
