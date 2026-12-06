#include "CppMaxLinesStaticTest.h"

#include "SourceFile.h"
#include "SourceFileDiscoverer.h"

CppMaxLinesStaticTest::CppMaxLinesStaticTest() {}

CppMaxLinesStaticTest::~CppMaxLinesStaticTest() {}

std::vector<SourceViolation> CppMaxLinesStaticTest::checkContent(const std::string& filePath, const std::string& content) const
{
    std::vector<SourceViolation> violations;
    SourceFile                   file(filePath, content);
    size_t                       lineCount = file.getLines().size();

    if (lineCount > maxLines)
    {
        violations.push_back(SourceViolation(filePath, lineCount, std::to_string(lineCount) + " lines", "C++ source file exceeds maximum of " + std::to_string(maxLines) + " lines"));
    }
    return violations;
}

std::vector<SourceViolation> CppMaxLinesStaticTest::checkDirectory(const std::string& directoryPath) const
{
    std::vector<SourceViolation> violations;
    SourceFileDiscoverer         discoverer;
    auto                         paths = discoverer.discoverFiles(directoryPath, { ".cpp" });

    for (const auto& path : paths)
    {
        SourceFile file           = SourceFile::loadFromFile(path);
        auto       fileViolations = checkContent(path, file.getContent());
        violations.insert(violations.end(), fileViolations.begin(), fileViolations.end());
    }
    return violations;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

#include "StaticAnalysisConfig.h"

TEST_CASE("CppMaxLinesStaticTest/AtLimit")
{
    CppMaxLinesStaticTest checker;
    std::string           content;
    for (size_t i = 0; i < 1000; i++)
    {
        content += "int x = 0;\n";
    }

    auto violations = checker.checkContent("sample.cpp", content);
    CHECK(violations.empty());
}

TEST_CASE("CppMaxLinesStaticTest/ExceedsLimit")
{
    CppMaxLinesStaticTest checker;
    std::string           content;
    for (size_t i = 0; i < 1001; i++)
    {
        content += "int x = 0;\n";
    }

    auto violations = checker.checkContent("sample.cpp", content);
    REQUIRE(violations.size() == 1);
    CHECK(violations[0].getLineNumber() == 1001);
}

TEST_CASE("CppMaxLinesStaticTest/ProjectScan")
{
    CppMaxLinesStaticTest checker;
    auto                  violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
