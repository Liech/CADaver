#include "Physics/RigidBody/CreateRigidBodyCommand.h"

#include "Core/Database/Database.h"
#include "Physics/RigidBody/RigidBodyAsset.h"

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
           "Purpose: Creates a new RigidBodyAsset SceneGraph node in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"isStatic\": <bool>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateRigidBodyCommand::isReadOnly() const
{
    return false;
}

void CreateRigidBodyCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    isStatic  = input["isStatic"].asBool();
}

Polyglot::Node CreateRigidBodyCommand::execute(Database& database)
{
    createdAsset = std::make_shared<RigidBodyAsset>(isStatic);
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);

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
    }
}

size_t CreateRigidBodyCommand::getUndoSize() const
{
    return sizeof(CreateRigidBodyCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
