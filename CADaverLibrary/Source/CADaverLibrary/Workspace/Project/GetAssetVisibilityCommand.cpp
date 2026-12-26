#include "Workspace/Project/GetAssetVisibilityCommand.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"

GetAssetVisibilityCommand::GetAssetVisibilityCommand() {}

GetAssetVisibilityCommand::~GetAssetVisibilityCommand() {}

std::string GetAssetVisibilityCommand::getType() const
{
    return "GetAssetVisibility";
}

int GetAssetVisibilityCommand::getVersion() const
{
    return 1;
}

std::string GetAssetVisibilityCommand::getDescription() const
{
    return "Command: GetAssetVisibility\n"
           "Version: 1\n"
           "Purpose: Queries the visibility state of an asset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetVisibility\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetVisibility\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"visible\": <bool>\n"
           "}";
}

bool GetAssetVisibilityCommand::isReadOnly() const
{
    return true;
}

void GetAssetVisibilityCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
}

Polyglot::Node GetAssetVisibilityCommand::execute(Database& database)
{
    auto asset = database.getProject().getAsset(assetGuid);
    if (!asset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    return createResponse({
      { "assetGuid", assetGuid.toString() },
      {   "visible",  asset->getVisible() }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetAssetVisibilityCommand/ReturnsCurrentVisibility")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    GetAssetVisibilityCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", asset->getId().toString() }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "GetAssetVisibility");
    CHECK(res.at("assetGuid").get<std::string>() == asset->getId().toString());
    CHECK(res.at("visible").get<bool>() == true);

    asset->setVisible(false);
    nlohmann::json resHidden = cmd.execute(database).toJson();
    CHECK(resHidden.at("visible").get<bool>() == false);
}

TEST_CASE("GetAssetVisibilityCommand/AssetNotFound")
{
    Database                  database;
    GetAssetVisibilityCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", CADacomb::GUID::random().toString() }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "Error");
    CHECK(res.at("command").get<std::string>() == "GetAssetVisibility");
    CHECK(res.at("errorType").get<std::string>() == "AssetNotFound");
}
#endif
