#include "FolderMaxFilesStaticTest.h"

#include "SourceFileDiscoverer.h"

#include <algorithm>
#include <filesystem>
#include <map>

FolderMaxFilesStaticTest::FolderMaxFilesStaticTest() {}

FolderMaxFilesStaticTest::~FolderMaxFilesStaticTest() {}

std::vector<SourceViolation> FolderMaxFilesStaticTest::checkPaths(const std::vector<std::string>& filePaths) const
{
    std::map<std::string, size_t> folderCounts;

    for (const auto& filePath : filePaths)
    {
        std::string folderPath = std::filesystem::path(filePath).parent_path().lexically_normal().string();
        std::replace(folderPath.begin(), folderPath.end(), '\\', '/');
        folderCounts[folderPath]++;
    }

    std::vector<SourceViolation> violations;
    for (const auto& entry : folderCounts)
    {
        if (entry.second > maxFilesPerFolder)
        {
            violations.push_back(
              SourceViolation(entry.first, entry.second, std::to_string(entry.second) + " files", "Folder exceeds maximum of " + std::to_string(maxFilesPerFolder) + " source files"));
        }
    }
    return violations;
}

std::vector<SourceViolation> FolderMaxFilesStaticTest::checkDirectory(const std::string& directoryPath) const
{
    SourceFileDiscoverer discoverer;
    auto                 paths = discoverer.discoverFiles(directoryPath, { ".h", ".cpp" });
    return checkPaths(paths);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

#include "StaticAnalysisConfig.h"

TEST_CASE("FolderMaxFilesStaticTest/AtLimit")
{
    FolderMaxFilesStaticTest checker;
    std::vector<std::string> paths;
    for (size_t i = 0; i < 10; i++)
    {
        paths.push_back("src/Class" + std::to_string(i) + ".h");
        paths.push_back("src/Class" + std::to_string(i) + ".cpp");
    }

    auto violations = checker.checkPaths(paths);
    CHECK(violations.empty());
}

TEST_CASE("FolderMaxFilesStaticTest/ExceedsLimit")
{
    FolderMaxFilesStaticTest checker;
    std::vector<std::string> paths;
    for (size_t i = 0; i < 10; i++)
    {
        paths.push_back("src/Class" + std::to_string(i) + ".h");
        paths.push_back("src/Class" + std::to_string(i) + ".cpp");
    }
    paths.push_back("src/Extra.h");

    auto violations = checker.checkPaths(paths);
    REQUIRE(violations.size() == 1);
    CHECK(violations[0].getFilePath() == "src");
    CHECK(violations[0].getLineNumber() == 21);
}

TEST_CASE("FolderMaxFilesStaticTest/SeparateFolders")
{
    FolderMaxFilesStaticTest checker;
    std::vector<std::string> paths;
    for (size_t i = 0; i < 15; i++)
    {
        paths.push_back("src/a/File" + std::to_string(i) + ".cpp");
        paths.push_back("src/b/File" + std::to_string(i) + ".cpp");
    }

    auto violations = checker.checkPaths(paths);
    CHECK(violations.empty());
}

TEST_CASE("FolderMaxFilesStaticTest/ProjectScan")
{
    FolderMaxFilesStaticTest checker;
    auto                     violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
