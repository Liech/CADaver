#include "Core/IO/LoadProjectCommand.h"

#include "Core/Database/Database.h"
#include "Core/IO/ProjectArchive.h"

LoadProjectCommand::LoadProjectCommand() {}

LoadProjectCommand::~LoadProjectCommand() {}

std::string LoadProjectCommand::getType() const
{
    return "LoadProject";
}

int LoadProjectCommand::getVersion() const
{
    return 1;
}

std::string LoadProjectCommand::getDescription() const
{
    return "Command: LoadProject\n"
           "Version: 1\n"
           "Purpose: Loads the full project state (assets, scene graph, and time) from binary .zip.cadaver archive bytes.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"LoadProject\",\n"
           "  \"version\": 1,\n"
           "  \"source\": <binary bytes>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"LoadProject\",\n"
           "  \"version\": 1\n"
           "}";
}

bool LoadProjectCommand::isReadOnly() const
{
    return false;
}

void LoadProjectCommand::setInput(const Polyglot::Node& node)
{
    source = Polyglot::Node(node["source"].asBinary());
}

Polyglot::Node LoadProjectCommand::execute(Database& database)
{
    ProjectArchive archive;
    if (!archive.load(source, database))
    {
        return createErrorResponse("LoadFailed", "Failed to load project archive");
    }

    return createResponse();
}

#ifdef ISTESTPROJECT
#include "Core/Execution/GatedDatabase.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("LoadProjectCommand/MissingOrNonBinarySourceReturnsError")
{
    GatedDatabase  db;
    Polyglot::Node emptyRes = db.execute({
      {    "type",          "LoadProject" },
      { "version",                      1 },
      {  "source", std::vector<uint8_t>{} }
    });
    CHECK(emptyRes["type"].asString() == "Error");

    Polyglot::Node pathRes = db.execute({
      {    "type",                  "LoadProject" },
      { "version",                              1 },
      {  "source", "nonexistent_file.zip.cadaver" }
    });
    CHECK(pathRes["type"].asString() == "Error");
}
#endif
