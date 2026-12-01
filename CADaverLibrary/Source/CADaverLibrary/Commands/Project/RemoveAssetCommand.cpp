#include "Commands/Project/RemoveAssetCommand.h"

#include "Database/Asset.h"
#include "Database/Database.h"

RemoveAssetCommand::RemoveAssetCommand() {}

RemoveAssetCommand::~RemoveAssetCommand() {}

std::string RemoveAssetCommand::getType() const
{
    return "RemoveAsset";
}

int RemoveAssetCommand::getVersion() const
{
    return 1;
}

std::string RemoveAssetCommand::getDescription() const
{
    return "Command: RemoveAsset\n"
           "Version: 1\n"
           "Purpose: Removes an asset from the project by GUID.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"RemoveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"RemoveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

void RemoveAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = node["assetGuid"].asString();
}

nlohmann::json RemoveAssetCommand::execute(Database& database)
{
    removedAsset = database.getProject().getAsset(assetGuid);
    if (!removedAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    removedTransformation = removedAsset->getWorldTransform();
    database.getProject().removeAsset(assetGuid);

    return createResponse({
      { "assetGuid", assetGuid.toString() }
    });
}

bool RemoveAssetCommand::isUndoable() const
{
    return removedAsset != nullptr;
}

void RemoveAssetCommand::undo(Database& database)
{
    if (removedAsset)
    {
        database.getProject().addAsset(removedAsset);
        database.getProject().setAssetTransformation(removedAsset->getId(), removedTransformation);
    }
}

void RemoveAssetCommand::redo(Database& database)
{
    if (removedAsset)
    {
        database.getProject().removeAsset(removedAsset->getId());
    }
}

size_t RemoveAssetCommand::getUndoSize() const
{
    return sizeof(RemoveAssetCommand) + (removedAsset ? removedAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include "Database/Asset/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("RemoveAssetCommand/UndoRestoresWorldTransform")
{
    Database   database;
    auto       asset           = std::make_shared<TriangulationAsset>();
    glm::dmat4 targetTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(4.0, 5.0, 6.0));
    database.getProject().addAsset(asset);
    REQUIRE(database.getProject().setAssetTransformation(asset->getId(), targetTransform));

    RemoveAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {      "type",             "RemoveAsset" },
      {   "version",                         1 },
      { "assetGuid", asset->getId().toString() }
    }));
    nlohmann::json result = cmd.execute(database);
    CHECK(result.at("type").get<std::string>() == "RemoveAsset");
    CHECK_FALSE(database.getProject().hasAsset(asset->getId()));

    cmd.undo(database);
    REQUIRE(database.getProject().hasAsset(asset->getId()));
    CHECK(asset->getWorldTransform() == targetTransform);

    cmd.redo(database);
    CHECK_FALSE(database.getProject().hasAsset(asset->getId()));
}
#endif
