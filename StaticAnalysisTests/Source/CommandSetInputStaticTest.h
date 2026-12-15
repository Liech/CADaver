#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Static analysis test ensuring Command::setInput does not use optional parameter branching (if, ?, .contains(), .value()).
class CommandSetInputStaticTest
{
  public:
    CommandSetInputStaticTest();
    virtual ~CommandSetInputStaticTest();

    std::vector<SourceViolation> checkContent(const std::string& filePath, const std::string& content) const;
    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;

  private:
    std::string stripCommentsAndStrings(const std::string& line) const;
};
