#include "FriendKeywordStaticTest.h"

#include "SourceFile.h"
#include "SourceFileDiscoverer.h"

#include <regex>

FriendKeywordStaticTest::FriendKeywordStaticTest() {}

FriendKeywordStaticTest::~FriendKeywordStaticTest() {}

std::string FriendKeywordStaticTest::stripCommentsAndStrings(const std::string& line) const
{
    static const std::regex commentPattern(R"(//.*$)");
    static const std::regex stringPattern(R"("(?:\\.|[^"\\])*")");
    static const std::regex charPattern(R"('(?:\\.|[^'\\])*')");

    std::string stripped = std::regex_replace(line, commentPattern, "");
    stripped             = std::regex_replace(stripped, stringPattern, "\"\"");
    stripped             = std::regex_replace(stripped, charPattern, "''");
    return stripped;
}

std::vector<SourceViolation> FriendKeywordStaticTest::checkContent(const std::string& filePath, const std::string& content) const
{
    std::vector<SourceViolation> violations;
    static const std::regex      pattern(R"(\bfriend\b)");

    SourceFile  file(filePath, content);
    const auto& lines = file.getLines();
    for (size_t i = 0; i < lines.size(); i++)
    {
        std::string code = stripCommentsAndStrings(lines[i]);
        if (std::regex_search(code, pattern))
        {
            violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Use of friend is forbidden"));
        }
    }
    return violations;
}

std::vector<SourceViolation> FriendKeywordStaticTest::checkDirectory(const std::string& directoryPath) const
{
    std::vector<SourceViolation> violations;
    SourceFileDiscoverer         discoverer;
    auto                         paths = discoverer.discoverFiles(directoryPath, { ".h", ".cpp" });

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

TEST_CASE("FriendKeywordStaticTest/UnitCheck")
{
    FriendKeywordStaticTest checker;
    auto                    classViolations = checker.checkContent("sample.h", "friend class Foo;");
    REQUIRE(classViolations.size() == 1);
    CHECK(classViolations[0].getLineNumber() == 1);

    auto functionViolations = checker.checkContent("sample.h", "friend void bar();");
    REQUIRE(functionViolations.size() == 1);
    CHECK(functionViolations[0].getLineNumber() == 1);

    auto cleanViolations = checker.checkContent("sample.h", "// friend class Bar;\nstd::string s = \"friend\";\nint friendlyCount = 0;");
    CHECK(cleanViolations.empty());
}

TEST_CASE("FriendKeywordStaticTest/ProjectScan")
{
    FriendKeywordStaticTest checker;
    auto                    violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
