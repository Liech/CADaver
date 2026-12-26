#include "OneEntityPerHeaderStaticTest.h"

#include "SourceFile.h"
#include "SourceFileDiscoverer.h"

#include <algorithm>
#include <regex>

OneEntityPerHeaderStaticTest::OneEntityPerHeaderStaticTest() {}

OneEntityPerHeaderStaticTest::~OneEntityPerHeaderStaticTest() {}

std::string OneEntityPerHeaderStaticTest::stripCommentsStringsAndPreprocessor(const std::string& content) const
{
    std::string out;
    out.reserve(content.size());

    size_t i           = 0;
    size_t length      = content.size();
    bool   atLineStart = true;

    if (length >= 3 && static_cast<unsigned char>(content[0]) == 0xEF && static_cast<unsigned char>(content[1]) == 0xBB && static_cast<unsigned char>(content[2]) == 0xBF)
    {
        i = 3;
    }

    while (i < length)
    {
        char c = content[i];

        if (c == '\n')
        {
            out.push_back('\n');
            atLineStart = true;
            i++;
            continue;
        }

        if (atLineStart && c == '#')
        {
            while (i < length)
            {
                if (content[i] == '\\' && i + 1 < length && content[i + 1] == '\n')
                {
                    out.push_back('\n');
                    i += 2;
                    continue;
                }
                if (content[i] == '\n')
                {
                    out.push_back('\n');
                    atLineStart = true;
                    i++;
                    break;
                }
                i++;
            }
            continue;
        }

        if (c != ' ' && c != '\t' && c != '\r')
        {
            atLineStart = false;
        }

        if (c == '/' && i + 1 < length && content[i + 1] == '/')
        {
            while (i < length && content[i] != '\n')
            {
                i++;
            }
            continue;
        }

        if (c == '/' && i + 1 < length && content[i + 1] == '*')
        {
            i += 2;
            while (i + 1 < length && !(content[i] == '*' && content[i + 1] == '/'))
            {
                if (content[i] == '\n')
                {
                    out.push_back('\n');
                }
                i++;
            }
            i = (i + 1 < length) ? i + 2 : length;
            continue;
        }

        if (c == '"' || c == '\'')
        {
            char quote = c;
            out.push_back(' ');
            i++;
            while (i < length)
            {
                if (content[i] == '\\' && i + 1 < length)
                {
                    if (content[i + 1] == '\n')
                    {
                        out.push_back('\n');
                    }
                    i += 2;
                    continue;
                }
                if (content[i] == '\n')
                {
                    out.push_back('\n');
                }
                if (content[i] == quote)
                {
                    i++;
                    break;
                }
                i++;
            }
            continue;
        }

        out.push_back(c);
        i++;
    }

    return out;
}

std::vector<SourceViolation> OneEntityPerHeaderStaticTest::checkContent(const std::string& filePath, const std::string& content) const
{
    std::vector<SourceViolation> violations;
    static const std::regex      entityPattern(R"(\b(enum(?:\s+(?:class|struct))?|class|struct)\b(?:\s+([A-Za-z_]\w*(?:::[A-Za-z_]\w*)*))?(?:\s*<[^;{}]*>)?(?:\s+final)?\s*(?::[^{;]+)?\{)");

    std::string stripped = stripCommentsStringsAndPreprocessor(content);
    SourceFile  file(filePath, content);
    const auto& lines = file.getLines();

    std::string firstSummary;
    size_t      entityCount = 0;
    size_t      lastPos     = 0;
    size_t      currentLine = 1;

    std::sregex_iterator it(stripped.begin(), stripped.end(), entityPattern);
    std::sregex_iterator end;
    for (; it != end; ++it)
    {
        const std::smatch& match = *it;
        size_t             pos   = static_cast<size_t>(match.position());
        currentLine += static_cast<size_t>(std::count(stripped.begin() + lastPos, stripped.begin() + pos, '\n'));
        lastPos = pos;

        std::string kind = match[1].str();
        std::string name = match[2].matched ? match[2].str() : "<anonymous>";
        entityCount++;

        if (entityCount == 1)
        {
            firstSummary = kind + " '" + name + "' at line " + std::to_string(currentLine);
        }
        else
        {
            std::string lineContent = (currentLine > 0 && currentLine <= lines.size()) ? lines[currentLine - 1] : "";
            std::string reason      = "Header defines multiple entities (found " + kind + " '" + name + "'; first was " + firstSummary + "). Only one class, struct, or enum is allowed per header";
            violations.push_back(SourceViolation(filePath, currentLine, lineContent, reason));
        }
    }

    return violations;
}

std::vector<SourceViolation> OneEntityPerHeaderStaticTest::checkDirectory(const std::string& directoryPath) const
{
    std::vector<SourceViolation> violations;
    SourceFileDiscoverer         discoverer;
    auto                         paths = discoverer.discoverFiles(directoryPath, { ".h", ".hpp" });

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

TEST_CASE("OneEntityPerHeaderStaticTest/UnitCheck")
{
    OneEntityPerHeaderStaticTest checker;

    auto singleClass = checker.checkContent("SingleClass.h", "class ForwardA;\nstruct ForwardB;\nenum class ForwardC : int;\nclass SingleClass : public Base<int, float>\n{\n  public:\n    void f(struct ForwardB* b);\n};\n");
    CHECK(singleClass.empty());

    auto singleEnumClass = checker.checkContent("SingleEnum.h", "enum class Color : unsigned int\n{\n    Red,\n    Green\n};\n");
    CHECK(singleEnumClass.empty());

    auto singleTemplate = checker.checkContent("SingleTemplate.h", "template <class T, class U = int>\nclass Box\n{\n  public:\n    T value;\n};\n");
    CHECK(singleTemplate.empty());

    auto commentsAndStrings = checker.checkContent("Clean.h", "// class Fake1 {};\n/* struct Fake2 {}; */\nclass Real\n{\n    const char* s = \"enum Fake3 { A };\";\n};\n");
    CHECK(commentsAndStrings.empty());

    auto twoStructs = checker.checkContent("TwoStructs.h", "struct First\n{\n    int a;\n};\nstruct Second\n{\n    int b;\n};\n");
    REQUIRE(twoStructs.size() == 1);
    CHECK(twoStructs[0].getLineNumber() == 5);

    auto nestedStruct = checker.checkContent("NestedStruct.h", "class Outer\n{\n  public:\n    struct Inner\n    {\n        int x;\n    };\n};\n");
    REQUIRE(nestedStruct.size() == 1);
    CHECK(nestedStruct[0].getLineNumber() == 4);

    auto nestedEnum = checker.checkContent("NestedEnum.h", "class Outer\n{\n  public:\n    enum class Mode\n    {\n        A,\n        B\n    };\n};\n");
    REQUIRE(nestedEnum.size() == 1);
    CHECK(nestedEnum[0].getLineNumber() == 4);

    auto nestedClass = checker.checkContent("NestedClass.h", "class Outer\n{\n    class Inner\n    {\n    };\n};\n");
    REQUIRE(nestedClass.size() == 1);
    CHECK(nestedClass[0].getLineNumber() == 3);
}

TEST_CASE("OneEntityPerHeaderStaticTest/ProjectScan")
{
    OneEntityPerHeaderStaticTest checker;
    auto                         violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
