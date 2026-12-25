#include "Physics/RigidBody/CreateRigidBodyCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Database.h"
#include "Physics/RigidBody/RigidBodyResource.h"

CreateRigidBodyCommand::CreateRigidBodyCommand() {}

CreateRigidBodyCommand::~CreateRigidBodyCommand() {}

std::string CreateRigidBodyCommand::getType() const
{
    return "CreateRigidBody";
}

int CreateRigidBodyCommand::getVersion() const
{
    return 1;
}

std::string CreateRigidBodyCommand::getDescription() const
{
    return "Command: CreateRigidBody\n"
           "Version: 1\n"
           "Purpose: Creates a new RigidBodyResource and optionally links it 1:1 to a target asset's Physics port.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"name\": <string>,\n"
           "  \"isStatic\": <bool>,\n"
           "  \"target\": <string> (empty string for unlinked, or target asset GUID)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

void CreateRigidBodyCommand::setInput(const Polyglot::Node& input)
{
    name     = input["name"].asString();
    isStatic = input["isStatic"].asBool();
    target   = CADacomb::GUID(input["target"].asString());
}

Polyglot::Node CreateRigidBodyCommand::execute(Database& database)
{
    createdAsset = std::make_shared<RigidBodyResource>(isStatic);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);
    linkToTarget(database);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateRigidBodyCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateRigidBodyCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateRigidBodyCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        linkToTarget(database);
    }
}

size_t CreateRigidBodyCommand::getUndoSize() const
{
    return sizeof(CreateRigidBodyCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

void CreateRigidBodyCommand::linkToTarget(Database& database) const
{
    if (target.isEmpty() || !createdAsset)
    {
        return;
    }

    database.getProject().linkResource(target, createdAsset->getId(), "Physics");
}
