#include "Workspace/Search/Documentation/GetDocumentationCommand.h"

#include "Core/Database/Database.h"
#include "Workspace/Search/Documentation/DocumentationLookup.h"

GetDocumentationCommand::GetDocumentationCommand()
  : category("")
  , name("")
{
}

GetDocumentationCommand::~GetDocumentationCommand() {}

std::string GetDocumentationCommand::getType() const
{
    return "GetDocumentation";
}

int GetDocumentationCommand::getVersion() const
{
    return 1;
}

std::string GetDocumentationCommand::getDescription() const
{
    return "Command: GetDocumentation\n"
           "Version: 1\n"
           "Purpose: Retrieves full documentation, JSON input/output schema, or complete text for a command, concept, asset, or note.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetDocumentation\",\n"
           "  \"version\": 1,\n"
           "  \"category\": \"Command\" | \"Concept\" | \"Asset\" | \"Note\",\n"
           "  \"name\": \"<string>\"\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetDocumentation\",\n"
           "  \"version\": 1,\n"
           "  \"category\": \"<string>\",\n"
           "  \"name\": \"<string>\",\n"
           "  \"content\": \"<string>\"\n"
           "}";
}

bool GetDocumentationCommand::isReadOnly() const
{
    return true;
}

void GetDocumentationCommand::setInput(const Polyglot::Node& node)
{
    category = node["category"].asString();
    name     = node["name"].asString();
}

Polyglot::Node GetDocumentationCommand::execute(Database& database)
{
    std::string content;
    std::string error;
    if (!DocumentationLookup::lookup(database.getProject(), category, name, content, error))
    {
        return createErrorResponse("NotFound", error);
    }

    return createResponse({
      { "category", category },
      {     "name",     name },
      {  "content",  content }
    });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetDocumentationCommand/CommandAndConcept")
{
    Database                db;
    GetDocumentationCommand cmd;

    nlohmann::json cmdInput = {
        {     "type", "GetDocumentation" },
        {  "version",                  1 },
        { "category",          "Command" },
        {     "name",   "CreateTextNote" }
    };
    cmd.setInput(cmdInput);
    nlohmann::json cmdRes = cmd.execute(db).toJson();

    REQUIRE(cmdRes.at("type") == "GetDocumentation");
    REQUIRE(!cmdRes.at("content").get<std::string>().empty());

    nlohmann::json conceptInput = {
        {     "type", "GetDocumentation" },
        {  "version",                  1 },
        { "category",          "Concept" },
        {     "name",             "STEP" }
    };
    cmd.setInput(conceptInput);
    nlohmann::json conceptRes = cmd.execute(db).toJson();

    REQUIRE(conceptRes.at("type") == "GetDocumentation");
    REQUIRE(!conceptRes.at("content").get<std::string>().empty());

    nlohmann::json notFoundInput = {
        {     "type",  "GetDocumentation" },
        {  "version",                   1 },
        { "category",           "Command" },
        {     "name", "UnknownCommandXYZ" }
    };
    cmd.setInput(notFoundInput);
    nlohmann::json notFoundRes = cmd.execute(db).toJson();
    REQUIRE(notFoundRes.at("type") == "Error");
    REQUIRE(notFoundRes.at("command") == "GetDocumentation");
    REQUIRE(notFoundRes.at("errorType") == "NotFound");
}
#endif
