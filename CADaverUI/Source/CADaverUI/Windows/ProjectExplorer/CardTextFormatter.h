#pragma once

#include <cstddef>
#include <string>

// Stateless helper formatting compact counts and single-line text previews for Project Explorer cards.
class CardTextFormatter final
{
  public:
    CardTextFormatter();
    virtual ~CardTextFormatter();

    static std::string formatCount(size_t count);
    static std::string formatSingleLinePreview(const std::string& text, size_t maxChars);
};
