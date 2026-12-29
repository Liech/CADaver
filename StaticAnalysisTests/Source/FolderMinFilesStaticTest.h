#pragma once

#include "SourceViolation.h"

#include <string>
#include <vector>

// Checks that no leaf folder contains fewer than the minimum allowed number of source files (.cpp and .h counted individually).
class FolderMinFilesStaticTest
{
  public:
    FolderMinFilesStaticTest();
    virtual ~FolderMinFilesStaticTest();

    std::vector<SourceViolation> checkDirectory(const std::string& directoryPath) const;
    std::vector<SourceViolation> checkPaths(const std::vector<std::string>& filePaths) const;

  private:
    static const size_t minFilesPerFolder = 6;
};
