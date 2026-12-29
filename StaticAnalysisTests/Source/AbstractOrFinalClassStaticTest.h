#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Checks that every class definition in headers is either abstract (declares a pure virtual method) or marked final.
class AbstractOrFinalClassStaticTest final
{
  public:
    AbstractOrFinalClassStaticTest();
    virtual ~AbstractOrFinalClassStaticTest();

    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;
    std::vector<SourceViolation> checkContent(const std::string& filePath, const std::string& content) const;

  private:
    std::string stripCommentsStringsAndPreprocessor(const std::string& content) const;
    size_t      findMatchingCloseBrace(const std::string& text, size_t openBracePos) const;
};
