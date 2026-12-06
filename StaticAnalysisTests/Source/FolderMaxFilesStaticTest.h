#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Checks that no folder contains more than the maximum allowed number of source files (.cpp and .h counted individually).
class FolderMaxFilesStaticTest
{
  public:
    FolderMaxFilesStaticTest();
    virtual ~FolderMaxFilesStaticTest();

    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;
    std::vector<SourceViolation> checkPaths(const std::vector<std::string>& filePaths) const;

  private:
    static const size_t maxFilesPerFolder = 20;
};
