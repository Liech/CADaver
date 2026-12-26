#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Checks that each header file defines at most one class, struct, or enum (including nested definitions).
class OneEntityPerHeaderStaticTest
{
  public:
    OneEntityPerHeaderStaticTest();
    virtual ~OneEntityPerHeaderStaticTest();

    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;
    std::vector<SourceViolation> checkContent(const std::string& filePath, const std::string& content) const;

  private:
    std::string stripCommentsStringsAndPreprocessor(const std::string& content) const;
};
