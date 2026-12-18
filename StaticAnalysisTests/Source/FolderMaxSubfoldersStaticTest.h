#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Checks that no folder contains more than the maximum allowed number of direct subfolders.
class FolderMaxSubfoldersStaticTest
{
  public:
    FolderMaxSubfoldersStaticTest();
    virtual ~FolderMaxSubfoldersStaticTest();

    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;
    std::vector<SourceViolation> checkPaths(const std::vector<std::string>& filePaths) const;

  private:
    static const size_t maxSubfoldersPerFolder = 7;
};
