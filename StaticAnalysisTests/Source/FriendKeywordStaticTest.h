#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Checks that source code contains no usages of the friend keyword.
class FriendKeywordStaticTest
{
  public:
    FriendKeywordStaticTest();
    virtual ~FriendKeywordStaticTest();

    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;
    std::vector<SourceViolation> checkContent(const std::string& filePath, const std::string& content) const;

  private:
    std::string stripCommentsAndStrings(const std::string& line) const;
};
