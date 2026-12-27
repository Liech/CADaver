#include "Physics/CollisionShape/CreateCollisionShapeCommand.h"

#include "Core/Database/Database.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"

#include <algorithm>

CreateCollisionShapeCommand::CreateCollisionShapeCommand() {}

CreateCollisionShapeCommand::~CreateCollisionShapeCommand() {}

std::string CreateCollisionShapeCommand::getType() const
{
    return "CreateCollisionShape";
}

int CreateCollisionShapeCommand::getVersion() const
{
    return 1;
}

std::string CreateCollisionShapeCommand::getDescription() const
{
    return "Command: CreateCollisionShape\n"
           "Version: 1\n"
           "Purpose: Creates a new CollisionShapeResource in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateCollisionShape\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"friction\": <double>,\n"
           "  \"restitution\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateCollisionShape\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateCollisionShapeCommand::isReadOnly() const
{
    return false;
}

void CreateCollisionShapeCommand::setInput(const Polyglot::Node& input)
{
    assetGuid   = CADacomb::GUID(input["assetGuid"].asString());
    name        = input["name"].asString();
    friction    = std::max(0.0, input["friction"].asDouble());
    restitution = std::clamp(input["restitution"].asDouble(), 0.0, 1.0);
}

Polyglot::Node CreateCollisionShapeCommand::execute(Database& database)
{
    createdAsset = std::make_shared<CollisionShapeResource>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setFriction(friction);
    createdAsset->setRestitution(restitution);
    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateCollisionShapeCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateCollisionShapeCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateCollisionShapeCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateCollisionShapeCommand::getUndoSize() const
{
    return sizeof(CreateCollisionShapeCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateCollisionShapeCommand/CreatesAndSupportsUndoRedo")
{
    Database                    database;
    CreateCollisionShapeCommand cmd;
    cmd.setInput(Polyglot::Node({
      {   "assetGuid", CADacomb::GUID::random().toString() },
      {        "name",                       "IceCollider" },
      {    "friction",                                0.05 },
      { "restitution",                                0.15 }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateCollisionShape");
    CADacomb::GUID assetId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(assetId));

    auto shape = std::dynamic_pointer_cast<CollisionShapeResource>(database.getProject().getAsset(assetId));
    REQUIRE(shape != nullptr);
    CHECK(shape->getName() == "IceCollider");
    CHECK(shape->getFriction() == Catch::Approx(0.05));
    CHECK(shape->getRestitution() == Catch::Approx(0.15));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(assetId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(assetId));
}
#endif
