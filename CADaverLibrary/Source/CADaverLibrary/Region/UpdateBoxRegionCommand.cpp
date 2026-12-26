#include "Region/UpdateBoxRegionCommand.h"

#include "Core/Database/Database.h"
#include "Region/BoxRegionAsset.h"

UpdateBoxRegionCommand::UpdateBoxRegionCommand() {}

UpdateBoxRegionCommand::~UpdateBoxRegionCommand() {}

std::string UpdateBoxRegionCommand::getType() const
{
    return "UpdateBoxRegion";
}

int UpdateBoxRegionCommand::getVersion() const
{
    return 1;
}

std::string UpdateBoxRegionCommand::getDescription() const
{
    return "Command: UpdateBoxRegion\n"
           "Version: 1\n"
           "Purpose: Updates the local min and max bounds of a BoxRegionAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateBoxRegion\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"min\": [<double>, <double>, <double>],\n"
           "  \"max\": [<double>, <double>, <double>]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateBoxRegion\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateBoxRegionCommand::isReadOnly() const
{
    return false;
}

void UpdateBoxRegionCommand::setInput(const Polyglot::Node& input)
{
    assetGuid                                = CADacomb::GUID(input["assetGuid"].asString());
    const std::vector<Polyglot::Node>& minPt = input["min"].asArray();
    const std::vector<Polyglot::Node>& maxPt = input["max"].asArray();
    newBounds = CADacomb::AABB3(glm::dvec3(minPt[0].asDouble(), minPt[1].asDouble(), minPt[2].asDouble()), glm::dvec3(maxPt[0].asDouble(), maxPt[1].asDouble(), maxPt[2].asDouble()));
}

Polyglot::Node UpdateBoxRegionCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto box = std::dynamic_pointer_cast<BoxRegionAsset>(found);
    if (!box)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a BoxRegionAsset: " + assetGuid.toString());
    }

    previousBounds = box->getBounds();
    box->setBounds(newBounds);
    executed = true;

    return createResponse();
}

bool UpdateBoxRegionCommand::isUndoable() const
{
    return executed;
}

void UpdateBoxRegionCommand::undo(Database& database)
{
    auto box = std::dynamic_pointer_cast<BoxRegionAsset>(database.getProject().getAsset(assetGuid));
    if (box)
    {
        box->setBounds(previousBounds);
    }
}

void UpdateBoxRegionCommand::redo(Database& database)
{
    auto box = std::dynamic_pointer_cast<BoxRegionAsset>(database.getProject().getAsset(assetGuid));
    if (box)
    {
        box->setBounds(newBounds);
    }
}

size_t UpdateBoxRegionCommand::getUndoSize() const
{
    return sizeof(UpdateBoxRegionCommand);
}

bool UpdateBoxRegionCommand::isMergeable() const
{
    return true;
}

bool UpdateBoxRegionCommand::merge(const Command& other)
{
    const UpdateBoxRegionCommand* otherCmd = dynamic_cast<const UpdateBoxRegionCommand*>(&other);
    if (!otherCmd || otherCmd->assetGuid != assetGuid)
    {
        return false;
    }

    newBounds = otherCmd->newBounds;
    return true;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateBoxRegionCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     box = std::make_shared<BoxRegionAsset>();
    box->setName("ClipBox");
    box->setBounds(CADacomb::AABB3(glm::dvec3(-1.0), glm::dvec3(1.0)));
    database.getProject().addAsset(box);

    UpdateBoxRegionCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid",                         box->getId().toString() },
      {       "min", std::vector<Polyglot::Node>{ -5.0, -4.0, -3.0 } },
      {       "max",    std::vector<Polyglot::Node>{ 5.0, 4.0, 3.0 } }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateBoxRegion");
    CHECK(box->getBounds().getMin().x == Catch::Approx(-5.0));
    CHECK(box->getBounds().getMax().z == Catch::Approx(3.0));

    cmd.undo(database);
    CHECK(box->getBounds().getMin().x == Catch::Approx(-1.0));
    CHECK(box->getBounds().getMax().z == Catch::Approx(1.0));

    cmd.redo(database);
    CHECK(box->getBounds().getMin().x == Catch::Approx(-5.0));
    CHECK(box->getBounds().getMax().z == Catch::Approx(3.0));
}
#endif
