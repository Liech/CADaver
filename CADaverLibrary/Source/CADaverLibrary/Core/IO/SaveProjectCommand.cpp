#include "Core/IO/SaveProjectCommand.h"

#include "Core/Database/Database.h"
#include "Core/IO/ProjectArchive.h"

SaveProjectCommand::SaveProjectCommand() {}

SaveProjectCommand::~SaveProjectCommand() {}

std::string SaveProjectCommand::getType() const
{
    return "SaveProject";
}

int SaveProjectCommand::getVersion() const
{
    return 1;
}

std::string SaveProjectCommand::getDescription() const
{
    return "Command: SaveProject\n"
           "Version: 1\n"
           "Purpose: Saves the full project state (assets, scene graph, selection, and time) to a .zip.cadaver archive.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SaveProject\",\n"
           "  \"version\": 1,\n"
           "  \"destination\": <callback or file path string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SaveProject\",\n"
           "  \"version\": 1\n"
           "}";
}

bool SaveProjectCommand::isReadOnly() const
{
    return true;
}

void SaveProjectCommand::setInput(const Polyglot::Node& node)
{
    destination = node["destination"];
}

Polyglot::Node SaveProjectCommand::execute(Database& database)
{
    ProjectArchive archive;
    if (!archive.save(database, destination))
    {
        return createErrorResponse("WriteFailed", "Failed to save project archive");
    }

    return createResponse();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Utility/IOValueGrabber.h"

#include <catch2/catch_test_macros.hpp>
#include <filesystem>

TEST_CASE("SaveProjectCommand/SaveAndLoadRoundTrip")
{
    GatedDatabase db;
    db.execute({
      {      "type",                    "CreateTextNote" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                              "Note" },
      {      "text",                       "Hello World" },
      {    "parent",                                  "" }
    });

    std::filesystem::path tempFile = std::filesystem::temp_directory_path() / ("cadaver_proj_" + CADacomb::GUID::random().toString() + ".zip.cadaver");
    Polyglot::Node        saveRes  = db.execute({
      {        "type",     "SaveProject" },
      {     "version",                 1 },
      { "destination", tempFile.string() }
    });
    REQUIRE(saveRes["type"].asString() == "SaveProject");
    REQUIRE(std::filesystem::exists(tempFile));

    const std::vector<uint8_t> archiveBytes = IOValueGrabber::grabBytes(Polyglot::Node(tempFile.string()));
    REQUIRE_FALSE(archiveBytes.empty());

    GatedDatabase  loadedDb;
    Polyglot::Node loadRes = loadedDb.execute({
      {    "type", "LoadProject" },
      { "version",             1 },
      {  "source",  archiveBytes }
    });
    REQUIRE(loadRes["type"].asString() == "LoadProject");
    REQUIRE(loadedDb
              .execute({
                {    "type", "GetAssetCount" },
                { "version",               1 }
    })["count"]
              .asInt() == 1);

    Polyglot::Node secondLoadRes = loadedDb.execute({
      {    "type", "LoadProject" },
      { "version",             1 },
      {  "source",  archiveBytes }
    });
    REQUIRE(secondLoadRes["type"].asString() == "LoadProject");
    REQUIRE(loadedDb
              .execute({
                {    "type", "GetAssetCount" },
                { "version",               1 }
    })["count"]
              .asInt() == 1);

    std::filesystem::remove(tempFile);
}
#endif
