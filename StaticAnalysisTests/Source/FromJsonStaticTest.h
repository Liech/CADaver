#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Static analysis test verifying that no ::fromJson() implementation uses 'if', '?', '.contains()', or '.value()' for optional fields.
class FromJsonStaticTest
{
  public:
    FromJsonStaticTest();
    virtual ~FromJsonStaticTest();

    std::vector<SourceViolation> checkContent(const std::string& filePath, const std::string& content) const;
    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;

  private:
    std::string stripCommentsAndStrings(const std::string& line) const;
};
