#include "Resources/Number/CreateTimeNumberCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Number/TimeNumberAsset.h"

CreateTimeNumberCommand::CreateTimeNumberCommand() {}

CreateTimeNumberCommand::~CreateTimeNumberCommand() {}

std::string CreateTimeNumberCommand::getType() const
{
    return "CreateTimeNumber";
}

int CreateTimeNumberCommand::getVersion() const
{
    return 1;
}

std::string CreateTimeNumberCommand::getDescription() const
{
    return "Command: CreateTimeNumber\n"
           "Version: 1\n"
           "Purpose: Creates a new TimeNumberAsset exposing the scene's current simulation/animation time.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateTimeNumber\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateTimeNumber\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateTimeNumberCommand::isReadOnly() const
{
    return false;
}

void CreateTimeNumberCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
}

Polyglot::Node CreateTimeNumberCommand::execute(Database& database)
{
    createdAsset = std::make_shared<TimeNumberAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateTimeNumberCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateTimeNumberCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateTimeNumberCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateTimeNumberCommand::getUndoSize() const
{
    return sizeof(CreateTimeNumberCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateTimeNumberCommand/CreatesAndSupportsUndoRedo")
{
    Database                database;
    CreateTimeNumberCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                              "time" }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateTimeNumber");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto asset = std::dynamic_pointer_cast<TimeNumberAsset>(database.getProject().getAsset(assetId));
    REQUIRE(asset != nullptr);
    CHECK(asset->getName() == "time");

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
