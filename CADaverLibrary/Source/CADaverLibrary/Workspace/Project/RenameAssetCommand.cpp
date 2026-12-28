#include "Workspace/Project/RenameAssetCommand.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"

RenameAssetCommand::RenameAssetCommand() {}

RenameAssetCommand::~RenameAssetCommand() {}

std::string RenameAssetCommand::getType() const
{
    return "RenameAsset";
}

int RenameAssetCommand::getVersion() const
{
    return 1;
}

std::string RenameAssetCommand::getDescription() const
{
    return "Command: RenameAsset\n"
           "Version: 1\n"
           "Purpose: Renames an asset in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"RenameAsset\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
           "  \"name\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"RenameAsset\",\n"
           "  \"version\": 1\n"
           "}";
}

bool RenameAssetCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> RenameAssetCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(asset, AssetAccessMode::ExclusiveWrite) };
}

void RenameAssetCommand::setInput(const Polyglot::Node& input)
{
    asset = CADacomb::GUID(input["asset"].asString());
    name  = input["name"].asString();
}

Polyglot::Node RenameAssetCommand::execute(Database& database)
{
    std::shared_ptr<Asset> target = database.getProject().getAsset(asset);
    if (!target)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + asset.toString());
    }

    previousName = target->getName();
    target->setName(name);
    return createResponse();
}

bool RenameAssetCommand::isUndoable() const
{
    return true;
}

void RenameAssetCommand::undo(Database& database)
{
    std::shared_ptr<Asset> target = database.getProject().getAsset(asset);
    if (target)
    {
        target->setName(previousName);
    }
}

void RenameAssetCommand::redo(Database& database)
{
    std::shared_ptr<Asset> target = database.getProject().getAsset(asset);
    if (target)
    {
        target->setName(name);
    }
}

size_t RenameAssetCommand::getUndoSize() const
{
    return sizeof(RenameAssetCommand) + name.size() + previousName.size();
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("RenameAssetCommand/RenamesAndSupportsUndoRedo")
{
    Database database;
    auto     target = std::make_shared<TriangulationAsset>();
    target->setName("Original");
    database.getProject().addAsset(target);

    RenameAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "asset", target->getId().toString() },
      {  "name",                  "Renamed" }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "RenameAsset");
    CHECK(target->getName() == "Renamed");

    cmd.undo(database);
    CHECK(target->getName() == "Original");

    cmd.redo(database);
    CHECK(target->getName() == "Renamed");
}

TEST_CASE("RenameAssetCommand/AssetNotFound")
{
    Database           database;
    RenameAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "asset", CADacomb::GUID::random().toString() },
      {  "name",                           "Renamed" }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "Error");
    CHECK(res.at("errorType").get<std::string>() == "AssetNotFound");
}
#endif
