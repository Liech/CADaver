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
           "Purpose: Loads the full project state (assets, scene graph, selection, and time) from a .zip.cadaver archive.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"LoadProject\",\n"
           "  \"version\": 1,\n"
           "  \"source\": <callback or file path string>\n"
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
    source = node["source"];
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

TEST_CASE("LoadProjectCommand/MissingSourceReturnsError")
{
    GatedDatabase  db;
    Polyglot::Node res = db.execute({
      {    "type",                  "LoadProject" },
      { "version",                              1 },
      {  "source", "nonexistent_file.zip.cadaver" }
    });
    CHECK(res["type"].asString() == "Error");
}
#endif
