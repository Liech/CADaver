#include "Resources/Number/CreateConstantNumberCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Number/ConstantNumberAsset.h"

CreateConstantNumberCommand::CreateConstantNumberCommand() {}

CreateConstantNumberCommand::~CreateConstantNumberCommand() {}

std::string CreateConstantNumberCommand::getType() const
{
    return "CreateConstantNumber";
}

int CreateConstantNumberCommand::getVersion() const
{
    return 1;
}

std::string CreateConstantNumberCommand::getDescription() const
{
    return "Command: CreateConstantNumber\n"
           "Version: 1\n"
           "Purpose: Creates a new ConstantNumberAsset in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateConstantNumber\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"value\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateConstantNumber\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateConstantNumberCommand::isReadOnly() const
{
    return false;
}

void CreateConstantNumberCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    value     = input["value"].asDouble();
}

Polyglot::Node CreateConstantNumberCommand::execute(Database& database)
{
    createdAsset = std::make_shared<ConstantNumberAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setValue(value);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateConstantNumberCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateConstantNumberCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateConstantNumberCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateConstantNumberCommand::getUndoSize() const
{
    return sizeof(CreateConstantNumberCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateConstantNumberCommand/CreatesAndSupportsUndoRedo")
{
    Database                    database;
    CreateConstantNumberCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                            "radius" },
      {     "value",                                1.25 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateConstantNumber");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto asset = std::dynamic_pointer_cast<ConstantNumberAsset>(database.getProject().getAsset(assetId));
    REQUIRE(asset != nullptr);
    CHECK(asset->getName() == "radius");
    CHECK(asset->getValue() == Catch::Approx(1.25));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
