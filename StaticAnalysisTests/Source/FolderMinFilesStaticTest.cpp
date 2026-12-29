#include "FolderMinFilesStaticTest.h"

#include "SourceFileDiscoverer.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

FolderMinFilesStaticTest::FolderMinFilesStaticTest() {}

FolderMinFilesStaticTest::~FolderMinFilesStaticTest() {}

std::vector<SourceViolation> FolderMinFilesStaticTest::checkPaths(const std::vector<std::string>& filePaths) const
{
    std::map<std::string, size_t> folderCounts;
    std::set<std::string>         nonLeafFolders;

    for (const auto& filePath : filePaths)
    {
        std::filesystem::path current    = std::filesystem::path(filePath).parent_path().lexically_normal();
        std::string           folderPath = current.string();
        std::replace(folderPath.begin(), folderPath.end(), '\\', '/');
        folderCounts[folderPath]++;

        while (current.has_parent_path())
        {
            std::filesystem::path parent = current.parent_path();
            if (parent == current || parent.empty())
            {
                break;
            }

            std::string parentStr = parent.string();
            std::replace(parentStr.begin(), parentStr.end(), '\\', '/');
            nonLeafFolders.insert(parentStr);
            current = parent;
        }
    }

    std::vector<SourceViolation> violations;
    for (const auto& entry : folderCounts)
    {
        if (std::filesystem::path(entry.first).filename() == "Source")
        {
            continue;
        }
        if (nonLeafFolders.count(entry.first) == 0 && entry.second < minFilesPerFolder)
        {
            violations.push_back(
              SourceViolation(entry.first, entry.second, std::to_string(entry.second) + " files", "Leaf folder has fewer than minimum of " + std::to_string(minFilesPerFolder) + " source files"));
        }
    }
    return violations;
}

std::vector<SourceViolation> FolderMinFilesStaticTest::checkDirectory(const std::string& directoryPath) const
{
    SourceFileDiscoverer discoverer;
    auto                 paths = discoverer.discoverFiles(directoryPath, { ".h", ".cpp" });
    return checkPaths(paths);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

#include "StaticAnalysisConfig.h"

TEST_CASE("FolderMinFilesStaticTest/AtMinimum")
{
    FolderMinFilesStaticTest checker;
    std::vector<std::string> paths;
    for (size_t i = 0; i < 3; i++)
    {
        paths.push_back("src/Class" + std::to_string(i) + ".h");
        paths.push_back("src/Class" + std::to_string(i) + ".cpp");
    }

    auto violations = checker.checkPaths(paths);
    CHECK(violations.empty());
}

TEST_CASE("FolderMinFilesStaticTest/BelowMinimum")
{
    FolderMinFilesStaticTest checker;
    std::vector<std::string> paths;
    for (size_t i = 0; i < 2; i++)
    {
        paths.push_back("src/Class" + std::to_string(i) + ".h");
        paths.push_back("src/Class" + std::to_string(i) + ".cpp");
    }
    paths.push_back("src/Extra.h");

    auto violations = checker.checkPaths(paths);
    REQUIRE(violations.size() == 1);
    CHECK(violations[0].getFilePath() == "src");
    CHECK(violations[0].getLineNumber() == 5);
}

TEST_CASE("FolderMinFilesStaticTest/NonLeafFolderIgnored")
{
    FolderMinFilesStaticTest checker;
    std::vector<std::string> paths;
    paths.push_back("src/Root.h");
    paths.push_back("src/Root.cpp");
    for (size_t i = 0; i < 3; i++)
    {
        paths.push_back("src/sub/Class" + std::to_string(i) + ".h");
        paths.push_back("src/sub/Class" + std::to_string(i) + ".cpp");
    }

    auto violations = checker.checkPaths(paths);
    CHECK(violations.empty());
}

TEST_CASE("FolderMinFilesStaticTest/RootSourceFolderIgnored")
{
    FolderMinFilesStaticTest checker;
    std::vector<std::string> paths = { "IntegrationTests/Source/Main.cpp" };

    auto violations = checker.checkPaths(paths);
    CHECK(violations.empty());
}

TEST_CASE("FolderMinFilesStaticTest/ProjectScan")
{
    FolderMinFilesStaticTest checker;
    auto                     violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
