#include "Geometry/Curve/Commands/CreateSplitCurveCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Curve/SplitCurveAsset.h"

#include <algorithm>

CreateSplitCurveCommand::CreateSplitCurveCommand() {}

CreateSplitCurveCommand::~CreateSplitCurveCommand() {}

std::string CreateSplitCurveCommand::getType() const
{
    return "CreateSplitCurve";
}

int CreateSplitCurveCommand::getVersion() const
{
    return 1;
}

std::string CreateSplitCurveCommand::getDescription() const
{
    return "Command: CreateSplitCurve\n"
           "Version: 1\n"
           "Purpose: Creates a new SplitCurveAsset in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateSplitCurve\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"mode\": \"FixedCount\"|\"Distance\",\n"
           "  \"count\": <size_t>,\n"
           "  \"distance\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateSplitCurve\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateSplitCurveCommand::isReadOnly() const
{
    return false;
}

void CreateSplitCurveCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    mode      = SplitCurveAsset::modeFromString(input["mode"].asString());
    count     = std::max<size_t>(input["count"].asSize(), 1);
    distance  = std::max(input["distance"].asDouble(), 1e-4);
}

Polyglot::Node CreateSplitCurveCommand::execute(Database& database)
{
    createdAsset = std::make_shared<SplitCurveAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setSplitMode(mode);
    createdAsset->setCount(count);
    createdAsset->setDistance(distance);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateSplitCurveCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateSplitCurveCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateSplitCurveCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateSplitCurveCommand::getUndoSize() const
{
    return sizeof(CreateSplitCurveCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateSplitCurveCommand/CreatesAndSupportsUndoRedo")
{
    Database                database;
    CreateSplitCurveCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                        "SpineSplit" },
      {      "mode",                        "FixedCount" },
      {     "count",              static_cast<size_t>(6) },
      {  "distance",                                 1.5 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateSplitCurve");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto split = std::dynamic_pointer_cast<SplitCurveAsset>(database.getProject().getAsset(assetId));
    REQUIRE(split != nullptr);
    CHECK(split->getCount() == 6);
    CHECK(split->getDistance() == Catch::Approx(1.5));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
