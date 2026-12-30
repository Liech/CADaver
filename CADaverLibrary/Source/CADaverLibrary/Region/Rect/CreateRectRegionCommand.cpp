#include "Region/Rect/CreateRectRegionCommand.h"

#include "Core/Database/Database.h"
#include "Region/Rect/RectRegionAsset.h"

CreateRectRegionCommand::CreateRectRegionCommand()
  : bounds(glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0))
{
}

CreateRectRegionCommand::~CreateRectRegionCommand() {}

std::string CreateRectRegionCommand::getType() const
{
    return "CreateRectRegion";
}

int CreateRectRegionCommand::getVersion() const
{
    return 1;
}

std::string CreateRectRegionCommand::getDescription() const
{
    return "Command: CreateRectRegion\n"
           "Version: 1\n"
           "Purpose: Creates a new RectRegionAsset in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRectRegion\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"min\": [<double>, <double>],\n"
           "  \"max\": [<double>, <double>]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRectRegion\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

void CreateRectRegionCommand::setInput(const Polyglot::Node& input)
{
    assetGuid                                = CADacomb::GUID(input["assetGuid"].asString());
    name                                     = input["name"].asString();
    const std::vector<Polyglot::Node>& minPt = input["min"].asArray();
    const std::vector<Polyglot::Node>& maxPt = input["max"].asArray();
    bounds                                   = AABB2(glm::dvec2(minPt[0].asDouble(), minPt[1].asDouble()), glm::dvec2(maxPt[0].asDouble(), maxPt[1].asDouble()));
}

void CreateRectRegionCommand::execute(Database& database)
{
    createdAsset = std::make_shared<RectRegionAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setBounds(bounds);
    database.getProject().addAsset(createdAsset);
}

bool CreateRectRegionCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateRectRegionCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateRectRegionCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateRectRegionCommand::getUndoSize() const
{
    return sizeof(CreateRectRegionCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateRectRegionCommand/CreatesAndSupportsUndoRedo")
{
    Database                database;
    CADacomb::GUID          assetId = CADacomb::GUID::random();
    CreateRectRegionCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid",                        assetId.toString() },
      {      "name",                             "PlaneRegion" },
      {       "min", std::vector<Polyglot::Node>{ -1.5, -2.0 } },
      {       "max",   std::vector<Polyglot::Node>{ 1.5, 2.0 } }
    }));

    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(assetId));

    auto rect = std::dynamic_pointer_cast<RectRegionAsset>(database.getProject().getAsset(assetId));
    REQUIRE(rect != nullptr);
    CHECK(rect->getName() == "PlaneRegion");
    CHECK(rect->getBounds().getMin().x == Catch::Approx(-1.5));
    CHECK(rect->getBounds().getMax().y == Catch::Approx(2.0));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
