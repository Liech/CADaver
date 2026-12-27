#include "Resources/ColorTable/CreateColorTableCommand.h"

#include "Core/Database/Database.h"
#include "Resources/ColorTable/ColorTableResource.h"

CreateColorTableCommand::CreateColorTableCommand() {}

CreateColorTableCommand::~CreateColorTableCommand() {}

std::string CreateColorTableCommand::getType() const
{
    return "CreateColorTable";
}

int CreateColorTableCommand::getVersion() const
{
    return 1;
}

std::string CreateColorTableCommand::getDescription() const
{
    return "Command: CreateColorTable\n"
           "Version: 1\n"
           "Purpose: Creates a new ColorTableResource in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateColorTable\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"colors\": [ [<float>, <float>, <float>, <float>], ... ]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateColorTable\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateColorTableCommand::isReadOnly() const
{
    return false;
}

void CreateColorTableCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    colors.clear();
    for (const Polyglot::Node& entry : input["colors"].asArray())
    {
        colors.push_back(CADacomb::Interpolation::Color::fromJson(entry.toJson()));
    }
}

Polyglot::Node CreateColorTableCommand::execute(Database& database)
{
    createdAsset = std::make_shared<ColorTableResource>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setColorTable(CADacomb::Interpolation::ColorTable(colors));
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateColorTableCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateColorTableCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateColorTableCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateColorTableCommand::getUndoSize() const
{
    return sizeof(CreateColorTableCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateColorTableCommand/CreatesAndSupportsUndoRedo")
{
    Database                database;
    CreateColorTableCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid",                                           CADacomb::GUID::random().toString()                    },
      {      "name",                                                                                        "Palette1" },
      {    "colors",
       std::vector<Polyglot::Node>{ Polyglot::Node(CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f).toJson()),
       Polyglot::Node(CADacomb::Interpolation::Color(1.0f, 0.0f, 0.0f, 1.0f).toJson()) }                              }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateColorTable");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto table = std::dynamic_pointer_cast<ColorTableResource>(database.getProject().getAsset(assetId));
    REQUIRE(table != nullptr);
    REQUIRE(table->getColorTable().getSize() == 2);
    CHECK(table->getColorTable().getColor(1).r == Catch::Approx(1.0f));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
