#include "CommandSetInputStaticTest.h"

#include "SourceFile.h"
#include "SourceFileDiscoverer.h"

#include <regex>

CommandSetInputStaticTest::CommandSetInputStaticTest() {}

CommandSetInputStaticTest::~CommandSetInputStaticTest() {}

std::string CommandSetInputStaticTest::stripCommentsAndStrings(const std::string& line) const
{
    static const std::regex commentPattern(R"(//.*$)");
    static const std::regex stringPattern(R"("(?:\\.|[^"\\])*")");
    static const std::regex charPattern(R"('(?:\\.|[^'\\])*')");

    std::string stripped = std::regex_replace(line, commentPattern, "");
    stripped             = std::regex_replace(stripped, stringPattern, "\"\"");
    stripped             = std::regex_replace(stripped, charPattern, "''");
    return stripped;
}

std::vector<SourceViolation> CommandSetInputStaticTest::checkContent(const std::string& filePath, const std::string& content) const
{
    std::vector<SourceViolation> violations;
    static const std::regex      setInputSignaturePattern(R"(\b[A-Za-z0-9_]*Command::setInput\s*\()");
    static const std::regex      ifPattern(R"(\bif\b)");
    static const std::regex      switchPattern(R"(\bswitch\b)");
    static const std::regex      ternaryPattern(R"(\?)");
    static const std::regex      containsPattern(R"(\.contains\s*\()");
    static const std::regex      valuePattern(R"(\.value\s*\()");

    SourceFile  file(filePath, content);
    const auto& lines          = file.getLines();
    bool        awaitingBody   = false;
    bool        insideSetInput = false;
    int         braceDepth     = 0;

    for (size_t i = 0; i < lines.size(); i++)
    {
        std::string code = stripCommentsAndStrings(lines[i]);

        if (!insideSetInput && !awaitingBody && std::regex_search(code, setInputSignaturePattern))
        {
            awaitingBody = true;
        }

        if (awaitingBody || insideSetInput)
        {
            for (char ch : code)
            {
                if (ch == '{')
                {
                    if (awaitingBody)
                    {
                        awaitingBody   = false;
                        insideSetInput = true;
                    }
                    braceDepth++;
                }
                else if (ch == '}' && insideSetInput)
                {
                    braceDepth--;
                    if (braceDepth == 0)
                    {
                        insideSetInput = false;
                    }
                }
            }

            if (insideSetInput || (!awaitingBody && braceDepth == 0 && code.find('{') != std::string::npos))
            {
                if (std::regex_search(code, ifPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Conditional 'if' is forbidden in Command::setInput (all parameters are mandatory)"));
                }
                if (std::regex_search(code, switchPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Conditional 'switch' is forbidden in Command::setInput (all parameters are mandatory)"));
                }
                if (std::regex_search(code, ternaryPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Ternary '?' is forbidden in Command::setInput (all parameters are mandatory)"));
                }
                if (std::regex_search(code, containsPattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Use of .contains() is forbidden in Command::setInput (all parameters are mandatory)"));
                }
                if (std::regex_search(code, valuePattern))
                {
                    violations.push_back(SourceViolation(filePath, i + 1, lines[i], "Use of .value() is forbidden in Command::setInput (all parameters are mandatory)"));
                }
            }
        }
    }

    return violations;
}

std::vector<SourceViolation> CommandSetInputStaticTest::checkDirectory(const std::string& directoryPath) const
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

TEST_CASE("CommandSetInputStaticTest/UnitCheck")
{
    CommandSetInputStaticTest checker;

    std::string badIf        = "void FooCommand::setInput(const Polyglot::Node& input)\n"
                               "{\n"
                               "    if (input.contains(\"name\"))\n"
                               "    {\n"
                               "        name = input[\"name\"].asString();\n"
                               "    }\n"
                               "}\n";
    auto        ifViolations = checker.checkContent("FooCommand.cpp", badIf);
    CHECK(ifViolations.size() == 2);

    std::string badTernary        = "void BarCommand::setInput(const Polyglot::Node& input)\n"
                                    "{\n"
                                    "    name = flag ? \"a\" : \"b\";\n"
                                    "}\n";
    auto        ternaryViolations = checker.checkContent("BarCommand.cpp", badTernary);
    REQUIRE(ternaryViolations.size() == 1);
    CHECK(ternaryViolations[0].getLineNumber() == 3);

    std::string badValue        = "void BazCommand::setInput(const Polyglot::Node& input)\n"
                                  "{\n"
                                  "    count = input.toJson().value(\"count\", 1);\n"
                                  "}\n";
    auto        valueViolations = checker.checkContent("BazCommand.cpp", badValue);
    REQUIRE(valueViolations.size() == 1);

    std::string badSwitch = "void QuxCommand::setInput(const Polyglot::Node& input)\n"
                            "{\n"
                            "    switch (input[\"mode\"].asInt()) { default: break; }\n"
                            "}\n";
    CHECK(checker.checkContent("QuxCommand.cpp", badSwitch).size() == 1);

    std::string clean = "void GoodCommand::setInput(const Polyglot::Node& input)\n"
                        "{\n"
                        "    // if? contains() value()\n"
                        "    name = input[\"name\"].asString();\n"
                        "    mode = parseMode(input[\"mode\"]);\n"
                        "}\n"
                        "Polyglot::Node GoodCommand::execute(Database& db)\n"
                        "{\n"
                        "    if (name.empty()) { return createResponse(); }\n"
                        "    return createResponse();\n"
                        "}\n";
    CHECK(checker.checkContent("GoodCommand.cpp", clean).empty());
}

TEST_CASE("CommandSetInputStaticTest/ProjectScan")
{
    CommandSetInputStaticTest checker;
    auto                      violations = checker.checkDirectory(StaticAnalysisConfig::getTargetDirectory());

    for (const auto& violation : violations)
    {
        UNSCOPED_INFO(violation.format());
    }
    CHECK(violations.empty());
}
#endif
