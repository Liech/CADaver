#include "Region/Rect/UpdateRectRegionCommand.h"

#include "Core/Database/Database.h"
#include "Region/Rect/RectRegionAsset.h"

#include <stdexcept>

UpdateRectRegionCommand::UpdateRectRegionCommand() {}

UpdateRectRegionCommand::~UpdateRectRegionCommand() {}

std::string UpdateRectRegionCommand::getType() const
{
    return "UpdateRectRegion";
}

int UpdateRectRegionCommand::getVersion() const
{
    return 1;
}

std::string UpdateRectRegionCommand::getDescription() const
{
    return "Command: UpdateRectRegion\n"
           "Version: 1\n"
           "Purpose: Updates the local min and max bounds of a RectRegionAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateRectRegion\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"min\": [<double>, <double>],\n"
           "  \"max\": [<double>, <double>]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateRectRegion\",\n"
           "  \"version\": 1\n"
           "}";
}

void UpdateRectRegionCommand::setInput(const Polyglot::Node& input)
{
    assetGuid                                = CADacomb::GUID(input["assetGuid"].asString());
    const std::vector<Polyglot::Node>& minPt = input["min"].asArray();
    const std::vector<Polyglot::Node>& maxPt = input["max"].asArray();
    newBounds                                = AABB2(glm::dvec2(minPt[0].asDouble(), minPt[1].asDouble()), glm::dvec2(maxPt[0].asDouble(), maxPt[1].asDouble()));
}

void UpdateRectRegionCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto rect = std::dynamic_pointer_cast<RectRegionAsset>(found);
    if (!rect)
    {
        throw std::runtime_error(std::string("InvalidAssetType") + ": " + ("Asset is not a RectRegionAsset: " + assetGuid.toString()));
    }

    previousBounds = rect->getBounds();
    rect->setBounds(newBounds);
    executed = true;
}

bool UpdateRectRegionCommand::isUndoable() const
{
    return executed;
}

void UpdateRectRegionCommand::undo(Database& database)
{
    auto rect = std::dynamic_pointer_cast<RectRegionAsset>(database.getProject().getAsset(assetGuid));
    if (rect)
    {
        rect->setBounds(previousBounds);
    }
}

void UpdateRectRegionCommand::redo(Database& database)
{
    auto rect = std::dynamic_pointer_cast<RectRegionAsset>(database.getProject().getAsset(assetGuid));
    if (rect)
    {
        rect->setBounds(newBounds);
    }
}

size_t UpdateRectRegionCommand::getUndoSize() const
{
    return sizeof(UpdateRectRegionCommand);
}

bool UpdateRectRegionCommand::isMergeable() const
{
    return true;
}

bool UpdateRectRegionCommand::merge(const Command& other)
{
    const UpdateRectRegionCommand* otherCmd = dynamic_cast<const UpdateRectRegionCommand*>(&other);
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

TEST_CASE("UpdateRectRegionCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     rect = std::make_shared<RectRegionAsset>();
    rect->setName("SliceRect");
    rect->setBounds(AABB2(glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0)));
    database.getProject().addAsset(rect);

    UpdateRectRegionCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid",                  rect->getId().toString() },
      {       "min", std::vector<Polyglot::Node>{ -5.0, -4.0 } },
      {       "max",   std::vector<Polyglot::Node>{ 5.0, 4.0 } }
    }));

    REQUIRE_NOTHROW(cmd.execute(database));
    CHECK(rect->getBounds().getMin().x == Catch::Approx(-5.0));
    CHECK(rect->getBounds().getMax().y == Catch::Approx(4.0));

    cmd.undo(database);
    CHECK(rect->getBounds().getMin().x == Catch::Approx(-1.0));
    CHECK(rect->getBounds().getMax().y == Catch::Approx(1.0));

    cmd.redo(database);
    CHECK(rect->getBounds().getMin().x == Catch::Approx(-5.0));
    CHECK(rect->getBounds().getMax().y == Catch::Approx(4.0));
}
#endif
