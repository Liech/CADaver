#include "Physics/CollisionShape/UpdateCollisionShapeCommand.h"

#include "Core/Database/Database.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"

#include <algorithm>

UpdateCollisionShapeCommand::UpdateCollisionShapeCommand() {}

UpdateCollisionShapeCommand::~UpdateCollisionShapeCommand() {}

std::string UpdateCollisionShapeCommand::getType() const
{
    return "UpdateCollisionShape";
}

int UpdateCollisionShapeCommand::getVersion() const
{
    return 1;
}

std::string UpdateCollisionShapeCommand::getDescription() const
{
    return "Command: UpdateCollisionShape\n"
           "Version: 1\n"
           "Purpose: Updates the friction and restitution of a CollisionShapeResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateCollisionShape\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"friction\": <double>,\n"
           "  \"restitution\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateCollisionShape\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateCollisionShapeCommand::isReadOnly() const
{
    return false;
}

void UpdateCollisionShapeCommand::setInput(const Polyglot::Node& input)
{
    assetGuid      = CADacomb::GUID(input["assetGuid"].asString());
    newFriction    = std::max(0.0, input["friction"].asDouble());
    newRestitution = std::clamp(input["restitution"].asDouble(), 0.0, 1.0);
}

Polyglot::Node UpdateCollisionShapeCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto shape = std::dynamic_pointer_cast<CollisionShapeResource>(found);
    if (!shape)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a CollisionShapeResource: " + assetGuid.toString());
    }

    previousFriction    = shape->getFriction();
    previousRestitution = shape->getRestitution();
    shape->setFriction(newFriction);
    shape->setRestitution(newRestitution);
    executed = true;

    return createResponse();
}

bool UpdateCollisionShapeCommand::isUndoable() const
{
    return executed;
}

void UpdateCollisionShapeCommand::undo(Database& database)
{
    auto shape = std::dynamic_pointer_cast<CollisionShapeResource>(database.getProject().getAsset(assetGuid));
    if (shape)
    {
        shape->setFriction(previousFriction);
        shape->setRestitution(previousRestitution);
    }
}

void UpdateCollisionShapeCommand::redo(Database& database)
{
    auto shape = std::dynamic_pointer_cast<CollisionShapeResource>(database.getProject().getAsset(assetGuid));
    if (shape)
    {
        shape->setFriction(newFriction);
        shape->setRestitution(newRestitution);
    }
}

size_t UpdateCollisionShapeCommand::getUndoSize() const
{
    return sizeof(UpdateCollisionShapeCommand);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateCollisionShapeCommand/UpdatesAndSupportsUndoRedo")
{
    Database database;
    auto     shape = std::make_shared<CollisionShapeResource>();
    shape->setName("Grip");
    shape->setFriction(0.2);
    shape->setRestitution(0.0);
    database.getProject().addAsset(shape);

    UpdateCollisionShapeCommand cmd;
    cmd.setInput(Polyglot::Node({
      {   "assetGuid", shape->getId().toString() },
      {    "friction",                       0.9 },
      { "restitution",                       0.6 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateCollisionShape");
    CHECK(shape->getFriction() == Catch::Approx(0.9));
    CHECK(shape->getRestitution() == Catch::Approx(0.6));

    cmd.undo(database);
    CHECK(shape->getFriction() == Catch::Approx(0.2));
    CHECK(shape->getRestitution() == Catch::Approx(0.0));

    cmd.redo(database);
    CHECK(shape->getFriction() == Catch::Approx(0.9));
    CHECK(shape->getRestitution() == Catch::Approx(0.6));
}
#endif
