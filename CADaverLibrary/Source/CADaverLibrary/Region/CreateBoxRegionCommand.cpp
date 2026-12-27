#include "Region/CreateBoxRegionCommand.h"

#include "Core/Database/Database.h"
#include "Region/BoxRegionAsset.h"

CreateBoxRegionCommand::CreateBoxRegionCommand()
  : bounds(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(1.0, 1.0, 1.0))
{
}

CreateBoxRegionCommand::~CreateBoxRegionCommand() {}

std::string CreateBoxRegionCommand::getType() const
{
    return "CreateBoxRegion";
}

int CreateBoxRegionCommand::getVersion() const
{
    return 1;
}

std::string CreateBoxRegionCommand::getDescription() const
{
    return "Command: CreateBoxRegion\n"
           "Version: 1\n"
           "Purpose: Creates a new BoxRegionAsset in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateBoxRegion\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"min\": [<double>, <double>, <double>],\n"
           "  \"max\": [<double>, <double>, <double>]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateBoxRegion\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateBoxRegionCommand::isReadOnly() const
{
    return false;
}

void CreateBoxRegionCommand::setInput(const Polyglot::Node& input)
{
    assetGuid                                = CADacomb::GUID(input["assetGuid"].asString());
    name                                     = input["name"].asString();
    const std::vector<Polyglot::Node>& minPt = input["min"].asArray();
    const std::vector<Polyglot::Node>& maxPt = input["max"].asArray();
    bounds = CADacomb::AABB3(glm::dvec3(minPt[0].asDouble(), minPt[1].asDouble(), minPt[2].asDouble()), glm::dvec3(maxPt[0].asDouble(), maxPt[1].asDouble(), maxPt[2].asDouble()));
}

Polyglot::Node CreateBoxRegionCommand::execute(Database& database)
{
    createdAsset = std::make_shared<BoxRegionAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setBounds(bounds);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateBoxRegionCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateBoxRegionCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateBoxRegionCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateBoxRegionCommand::getUndoSize() const
{
    return sizeof(CreateBoxRegionCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateBoxRegionCommand/CreatesAndSupportsUndoRedo")
{
    Database               database;
    CreateBoxRegionCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid",             CADacomb::GUID::random().toString() },
      {      "name",                                    "BakeRegion" },
      {       "min", std::vector<Polyglot::Node>{ -1.5, -2.0, -3.0 } },
      {       "max",    std::vector<Polyglot::Node>{ 1.5, 2.0, 3.0 } }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateBoxRegion");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto box = std::dynamic_pointer_cast<BoxRegionAsset>(database.getProject().getAsset(assetId));
    REQUIRE(box != nullptr);
    CHECK(box->getName() == "BakeRegion");
    CHECK(box->getBounds().getMin().x == Catch::Approx(-1.5));
    CHECK(box->getBounds().getMax().z == Catch::Approx(3.0));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
