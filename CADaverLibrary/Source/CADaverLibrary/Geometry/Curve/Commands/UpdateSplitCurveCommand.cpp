#include "Geometry/Curve/Commands/UpdateSplitCurveCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Curve/SplitCurveAsset.h"

#include <algorithm>

UpdateSplitCurveCommand::UpdateSplitCurveCommand() {}

UpdateSplitCurveCommand::~UpdateSplitCurveCommand() {}

std::string UpdateSplitCurveCommand::getType() const
{
    return "UpdateSplitCurve";
}

int UpdateSplitCurveCommand::getVersion() const
{
    return 1;
}

std::string UpdateSplitCurveCommand::getDescription() const
{
    return "Command: UpdateSplitCurve\n"
           "Version: 1\n"
           "Purpose: Updates the split mode, count, and distance parameters of a SplitCurveAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSplitCurve\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"mode\": \"FixedCount\"|\"Distance\",\n"
           "  \"count\": <size_t>,\n"
           "  \"distance\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSplitCurve\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateSplitCurveCommand::isReadOnly() const
{
    return false;
}

void UpdateSplitCurveCommand::setInput(const Polyglot::Node& input)
{
    assetGuid   = CADacomb::GUID(input["assetGuid"].asString());
    newMode     = SplitCurveAsset::modeFromString(input["mode"].asString());
    newCount    = std::max<size_t>(input["count"].asSize(), 1);
    newDistance = std::max(input["distance"].asDouble(), 1e-4);
}

Polyglot::Node UpdateSplitCurveCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto splitAsset = std::dynamic_pointer_cast<SplitCurveAsset>(found);
    if (!splitAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a SplitCurveAsset: " + assetGuid.toString());
    }

    previousMode     = splitAsset->getSplitMode();
    previousCount    = splitAsset->getCount();
    previousDistance = splitAsset->getDistance();

    splitAsset->setSplitMode(newMode);
    splitAsset->setCount(newCount);
    splitAsset->setDistance(newDistance);

    executed = true;
    return createResponse();
}

bool UpdateSplitCurveCommand::isUndoable() const
{
    return executed;
}

void UpdateSplitCurveCommand::undo(Database& database)
{
    auto splitAsset = std::dynamic_pointer_cast<SplitCurveAsset>(database.getProject().getAsset(assetGuid));
    if (splitAsset)
    {
        splitAsset->setSplitMode(previousMode);
        splitAsset->setCount(previousCount);
        splitAsset->setDistance(previousDistance);
    }
}

void UpdateSplitCurveCommand::redo(Database& database)
{
    auto splitAsset = std::dynamic_pointer_cast<SplitCurveAsset>(database.getProject().getAsset(assetGuid));
    if (splitAsset)
    {
        splitAsset->setSplitMode(newMode);
        splitAsset->setCount(newCount);
        splitAsset->setDistance(newDistance);
    }
}

size_t UpdateSplitCurveCommand::getUndoSize() const
{
    return sizeof(UpdateSplitCurveCommand);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateSplitCurveCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     split = std::make_shared<SplitCurveAsset>();
    split->setName("Split1");
    split->setSplitMode(CADacomb::CAD::CurveSplitMode::FixedCount);
    split->setCount(5);
    split->setDistance(1.0);
    database.getProject().addAsset(split);

    UpdateSplitCurveCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", split->getId().toString() },
      {      "mode",                "Distance" },
      {     "count",    static_cast<size_t>(5) },
      {  "distance",                       2.5 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateSplitCurve");
    CHECK(split->getSplitMode() == CADacomb::CAD::CurveSplitMode::Distance);
    CHECK(split->getDistance() == Catch::Approx(2.5));

    cmd.undo(database);
    CHECK(split->getSplitMode() == CADacomb::CAD::CurveSplitMode::FixedCount);
    CHECK(split->getCount() == 5);
    CHECK(split->getDistance() == Catch::Approx(1.0));

    cmd.redo(database);
    CHECK(split->getSplitMode() == CADacomb::CAD::CurveSplitMode::Distance);
}
#endif
