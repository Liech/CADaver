#include "Workspace/Preferences/Queries/GetSVOPreferencesCommand.h"

#include "Core/Database/Database.h"

GetSVOPreferencesCommand::GetSVOPreferencesCommand() {}

GetSVOPreferencesCommand::~GetSVOPreferencesCommand() {}

std::string GetSVOPreferencesCommand::getType() const
{
    return "GetSVOPreferences";
}

int GetSVOPreferencesCommand::getVersion() const
{
    return 1;
}

std::string GetSVOPreferencesCommand::getDescription() const
{
    return "Command: GetSVOPreferences\n"
           "Version: 1\n"
           "Purpose: Queries current GPU Sparse Voxel Octree (SVO) raycasting preferences.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSVOPreferences\",\n"
           "  \"version\": 1\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSVOPreferences\",\n"
           "  \"version\": 1,\n"
           "  \"preferences\": <object>\n"
           "}";
}

bool GetSVOPreferencesCommand::isReadOnly() const
{
    return true;
}

Polyglot::Node GetSVOPreferencesCommand::execute(Database& database)
{
    const auto& svoPreferences = database.getPreferences().getSVOPreferences();

    return createResponse({
      { "preferences", svoPreferences.toJson() }
    });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetSVOPreferencesCommand/DefaultPreferences")
{
    Database                 database;
    GetSVOPreferencesCommand cmd;

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "GetSVOPreferences");
    CHECK(result.at("version") == 1);
    CHECK(result.at("preferences").is_object());
    CHECK(result.at("preferences").contains("maxDepth"));
}
#endif
