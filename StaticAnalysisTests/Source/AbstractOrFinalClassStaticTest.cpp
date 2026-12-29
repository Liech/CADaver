#include "AbstractOrFinalClassStaticTest.h"

#include "SourceFile.h"
#include "SourceFileDiscoverer.h"

#include <algorithm>
#include <regex>

AbstractOrFinalClassStaticTest::AbstractOrFinalClassStaticTest() {}

AbstractOrFinalClassStaticTest::~AbstractOrFinalClassStaticTest() {}

std::string AbstractOrFinalClassStaticTest::stripCommentsStringsAndPreprocessor(const std::string& content) const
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

size_t AbstractOrFinalClassStaticTest::findMatchingCloseBrace(const std::string& text, size_t openBracePos) const
{
    int depth = 1;
    for (size_t i = openBracePos + 1; i < text.size(); i++)
    {
        if (text[i] == '{')
        {
            depth++;
        }
        else if (text[i] == '}')
        {
            depth--;
            if (depth == 0)
            {
                return i;
            }
        }
    }
    return text.size();
}

std::vector<SourceViolation> AbstractOrFinalClassStaticTest::checkContent(const std::string& filePath, const std::string& content) const
{
    std::vector<SourceViolation> violations;
    static const std::regex      classPattern(R"(\b(?:(enum)\s+)?class\s+([A-Za-z_]\w*(?:::[A-Za-z_]\w*)*)(?:\s*<[^;{}]*>)?(?:\s+(final))?\s*(?::[^{;]+)?\{)");
    static const std::regex      pureVirtualPattern(R"(\)\s*(?:const\b\s*)?(?:volatile\b\s*)?(?:noexcept(?:\([^)]*\))?\b\s*)?(?:override\b\s*)?=\s*0\s*;)");

    std::string stripped = stripCommentsStringsAndPreprocessor(content);
    SourceFile  file(filePath, content);
    const auto& lines = file.getLines();

    size_t lastPos     = 0;
    size_t currentLine = 1;

    std::sregex_iterator it(stripped.begin(), stripped.end(), classPattern);
    std::sregex_iterator end;
    for (; it != end; ++it)
    {
        const std::smatch& match = *it;
        size_t             pos   = static_cast<size_t>(match.position());
        currentLine += static_cast<size_t>(std::count(stripped.begin() + lastPos, stripped.begin() + pos, '\n'));
        lastPos = pos;

        if (match[1].matched)
        {
            continue;
        }

        if (match[3].matched)
        {
            continue;
        }

        size_t      openBracePos  = pos + static_cast<size_t>(match.length()) - 1;
        size_t      closeBracePos = findMatchingCloseBrace(stripped, openBracePos);
        std::string body          = stripped.substr(openBracePos + 1, closeBracePos - openBracePos - 1);

        if (std::regex_search(body, pureVirtualPattern))
        {
            continue;
        }

        std::string name        = match[2].str();
        std::string lineContent = (currentLine > 0 && currentLine <= lines.size()) ? lines[currentLine - 1] : "";
        std::string reason      = "Class '" + name + "' must be either abstract (at least one '= 0' method) or marked 'final'";
        violations.push_back(SourceViolation(filePath, currentLine, lineContent, reason));
    }

    return violations;
}

std::vector<SourceViolation> AbstractOrFinalClassStaticTest::checkDirectory(const std::string& directoryPath) const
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

TEST_CASE("AbstractOrFinalClassStaticTest/UnitCheck")
{
    AbstractOrFinalClassStaticTest checker;

    CHECK(checker.checkContent("FinalStandalone.h", "class Widget final\n{\n  public:\n    int x = 0;\n};\n").empty());
    CHECK(checker.checkContent("FinalDerived.h", "class Child final : public Parent\n{\n  public:\n    void f() override;\n};\n").empty());
    CHECK(checker.checkContent("Abstract.h", "class Interface\n{\n  public:\n    virtual ~Interface();\n    virtual void f() const = 0;\n};\n").empty());
    CHECK(checker.checkContent("EnumClass.h", "enum class Mode : int\n{\n    A,\n    B\n};\n").empty());
    CHECK(checker.checkContent("ForwardDecl.h", "class Foo;\nclass Bar;\n").empty());
    CHECK(checker.checkContent("TemplateFinal.h", "template <class T>\nclass Box final\n{\n  public:\n    T value;\n};\n").empty());
    CHECK(checker.checkContent("StructData.h", "struct Data\n{\n    int x;\n};\n").empty());

    auto concreteWithMemberInit = checker.checkContent("Concrete.h", "class Counter\n{\n  public:\n    int count = 0;\n};\n");
    REQUIRE(concreteWithMemberInit.size() == 1);
    CHECK(concreteWithMemberInit[0].getLineNumber() == 1);

    auto concreteDerived = checker.checkContent("ConcreteDerived.h", "class Derived : public Base\n{\n  public:\n    void f() override;\n};\n");
    REQUIRE(concreteDerived.size() == 1);
    CHECK(concreteDerived[0].getLineNumber() == 1);
}

TEST_CASE("AbstractOrFinalClassStaticTest/ProjectScan")
{
    AbstractOrFinalClassStaticTest checker;
    auto                           violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
