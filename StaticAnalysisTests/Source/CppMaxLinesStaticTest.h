#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Checks that C++ source files do not exceed the maximum allowed line count.
class CppMaxLinesStaticTest
{
  public:
    CppMaxLinesStaticTest();
    virtual ~CppMaxLinesStaticTest();

    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;
    std::vector<SourceViolation> checkContent(const std::string& filePath, const std::string& content) const;

  private:
    static const size_t maxLines = 1000;
};
