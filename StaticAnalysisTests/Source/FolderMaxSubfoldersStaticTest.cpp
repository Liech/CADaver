#include "FolderMaxSubfoldersStaticTest.h"

#include "SourceFileDiscoverer.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

FolderMaxSubfoldersStaticTest::FolderMaxSubfoldersStaticTest() {}

FolderMaxSubfoldersStaticTest::~FolderMaxSubfoldersStaticTest() {}

std::vector<SourceViolation> FolderMaxSubfoldersStaticTest::checkPaths(const std::vector<std::string>& filePaths) const
{
    std::map<std::string, std::set<std::string>> directSubfolders;

    for (const auto& filePath : filePaths)
    {
        std::filesystem::path current = std::filesystem::path(filePath).parent_path().lexically_normal();
        while (current.has_parent_path())
        {
            std::filesystem::path parent = current.parent_path();
            if (parent == current || parent.empty())
            {
                break;
            }

            std::string parentStr = parent.string();
            std::replace(parentStr.begin(), parentStr.end(), '\\', '/');

            std::string childName = current.filename().string();
            if (!childName.empty() && childName != ".")
            {
                directSubfolders[parentStr].insert(childName);
            }

            current = parent;
        }
    }

    std::vector<SourceViolation> violations;
    for (const auto& entry : directSubfolders)
    {
        if (entry.second.size() > maxSubfoldersPerFolder)
        {
            violations.push_back(SourceViolation(entry.first, entry.second.size(), std::to_string(entry.second.size()) + " subfolders",
                                                 "Folder exceeds maximum of " + std::to_string(maxSubfoldersPerFolder) + " direct subfolders"));
        }
    }
    return violations;
}

std::vector<SourceViolation> FolderMaxSubfoldersStaticTest::checkDirectory(const std::string& directoryPath) const
{
    SourceFileDiscoverer discoverer;
    auto                 paths = discoverer.discoverFiles(directoryPath, { ".h", ".cpp", ".slang" });
    return checkPaths(paths);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

#include "StaticAnalysisConfig.h"

TEST_CASE("FolderMaxSubfoldersStaticTest/AtLimit")
{
    FolderMaxSubfoldersStaticTest checker;
    std::vector<std::string>      paths;
    for (size_t i = 0; i < 7; i++)
    {
        paths.push_back("src/sub" + std::to_string(i) + "/File.h");
        paths.push_back("src/sub" + std::to_string(i) + "/File.cpp");
    }

    auto violations = checker.checkPaths(paths);
    CHECK(violations.empty());
}

TEST_CASE("FolderMaxSubfoldersStaticTest/ExceedsLimit")
{
    FolderMaxSubfoldersStaticTest checker;
    std::vector<std::string>      paths;
    for (size_t i = 0; i < 8; i++)
    {
        paths.push_back("src/sub" + std::to_string(i) + "/File.h");
    }

    auto violations = checker.checkPaths(paths);
    REQUIRE(violations.size() == 1);
    CHECK(violations[0].getFilePath() == "src");
    CHECK(violations[0].getLineNumber() == 8);
}

TEST_CASE("FolderMaxSubfoldersStaticTest/NestedFolders")
{
    FolderMaxSubfoldersStaticTest checker;
    std::vector<std::string>      paths;
    for (size_t i = 0; i < 5; i++)
    {
        for (size_t j = 0; j < 5; j++)
        {
            paths.push_back("src/cat" + std::to_string(i) + "/sub" + std::to_string(j) + "/File.h");
        }
    }

    auto violations = checker.checkPaths(paths);
    CHECK(violations.empty());
}

TEST_CASE("FolderMaxSubfoldersStaticTest/ProjectScan")
{
    FolderMaxSubfoldersStaticTest checker;
    auto                          violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
