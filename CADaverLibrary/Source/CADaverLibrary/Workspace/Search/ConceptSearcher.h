#pragma once

#include "Workspace/Search/Concept/ConceptFactory.h"
#include "Workspace/Search/SearchMatcher.h"
#include "Workspace/Search/Searcher.h"

// Searcher querying conceptual documentation and file format specifications.
class ConceptSearcher final : public Searcher
{
  public:
    ConceptSearcher();
    explicit ConceptSearcher(const ConceptFactory& factory);
    virtual ~ConceptSearcher();

    std::vector<SearchResult> search(const std::string& query) override;

  private:
    SearchMatcher  matcher;
    ConceptFactory factory;
};
