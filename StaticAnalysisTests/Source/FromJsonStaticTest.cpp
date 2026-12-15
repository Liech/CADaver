#include "FromJsonStaticTest.h"

#include "SourceFile.h"
#include "SourceFileDiscoverer.h"

#include <regex>

FromJsonStaticTest::FromJsonStaticTest() {}

FromJsonStaticTest::~FromJsonStaticTest() {}

std::string FromJsonStaticTest::stripCommentsAndStrings(const std::string& line) const
{
    static const std::regex commentPattern(R"(//.*$)");
    static const std::regex stringPattern(R"("(?:\\.|[^"\\])*")");
    static const std::regex charPattern(R"('(?:\\.|[^'\\])*')");

    std::string stripped = std::regex_replace(line, commentPattern, "");
    stripped             = std::regex_replace(stripped, stringPattern, "\"\"");
    stripped             = std::regex_replace(stripped, charPattern, "''");
    return stripped;
}

std::vector<SourceViolation> FromJsonStaticTest::checkContent(const std::string& filePath, const std::string& content) const
{
    std::vector<SourceViolation> violations;
    static const std::regex      fromJsonSignaturePattern(R"(\b[A-Za-z0-9_]+::fromJson\s*\()");
    static const std::regex      ifPattern(R"(\bif\b)");
    static const std::regex      switchPattern(R"(\bswitch\b)");
    static const std::regex      ternaryPattern(R"(\?)");
    static const std::regex      containsPattern(R"(\.contains\s*\()");
    static const std::regex      valuePattern(R"(\.value\s*\()");

    SourceFile  file(filePath, content);
    const auto& lines          = file.getLines();
    bool        awaitingBody   = false;
    bool        insideFromJson = false;
    int         braceDepth     = 0;

    for (size_t i = 0; i < lines.size(); i++)
    {
        std::string code = stripCommentsAndStrings(lines[i]);

        if (!insideFromJson && !awaitingBody && code.find("::fromJson") != std::string::npos && code.find(';') == std::string::npos && code.find('=') == std::string::npos &&
            code.find("return ") == std::string::npos && std::regex_search(code, fromJsonSignaturePattern))
        {
            awaitingBody = true;
        }

        if (awaitingBody || insideFromJson)
        {
            for (char ch : code)
            {
                if (ch == '{')
                {
                    if (awaitingBody)
                    {
                        awaitingBody   = false;
                        insideFromJson = true;
                    }
                    braceDepth++;
                }
                else if (ch == '}' && insideFromJson)
                {
                    braceDepth--;
                    if (braceDepth == 0)
                    {
                        insideFromJson = false;
                    }
                }
            }

            if (insideFromJson || (!awaitingBody && braceDepth == 0 && code.find('{') != std::string::npos))
            {
                if (std::regex_search(code, ifPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Conditional 'if' is forbidden in ::fromJson"));
                }
                if (std::regex_search(code, switchPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Conditional 'switch' is forbidden in ::fromJson"));
                }
                if (std::regex_search(code, ternaryPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Ternary '?' is forbidden in ::fromJson"));
                }
                if (std::regex_search(code, containsPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Use of .contains() is forbidden in ::fromJson"));
                }
                if (std::regex_search(code, valuePattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Use of .value() is forbidden in ::fromJson"));
                }
            }
        }
    }

    return violations;
}

std::vector<SourceViolation> FromJsonStaticTest::checkDirectory(const std::string& directoryPath) const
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

TEST_CASE("FromJsonStaticTest/UnitCheck")
{
    FromJsonStaticTest checker;

    std::string badIf        = "void Foo::fromJson(const nlohmann::json& json)\n"
                               "{\n"
                               "    if (json.contains(\"name\"))\n"
                               "    {\n"
                               "        name = json.at(\"name\").get<std::string>();\n"
                               "    }\n"
                               "}\n";
    auto        ifViolations = checker.checkContent("Foo.cpp", badIf);
    CHECK(ifViolations.size() == 2);

    std::string badTernary = "void Bar::fromJson(const nlohmann::json& json)\n"
                             "{\n"
                             "    dim = d > 0 ? d : 1;\n"
                             "}\n";
    CHECK(checker.checkContent("Bar.cpp", badTernary).size() == 1);

    std::string badValue = "void Baz::fromJson(const nlohmann::json& json)\n"
                           "{\n"
                           "    count = json.value(\"count\", 1);\n"
                           "}\n";
    CHECK(checker.checkContent("Baz.cpp", badValue).size() == 1);

    std::string badSwitch = "void Qux::fromJson(const nlohmann::json& json)\n"
                            "{\n"
                            "    switch (json.at(\"Version\").get<int>()) { default: break; }\n"
                            "}\n";
    CHECK(checker.checkContent("Qux.cpp", badSwitch).size() == 1);

    std::string clean = "void Good::fromJson(const nlohmann::json& json)\n"
                        "{\n"
                        "    assert(json.at(\"Version\").get<int>() == 1);\n"
                        "    name = json.at(\"Name\").get<std::string>();\n"
                        "}\n";
    CHECK(checker.checkContent("Good.cpp", clean).empty());
}

TEST_CASE("FromJsonStaticTest/ProjectScan")
{
    FromJsonStaticTest checker;
    auto               violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
