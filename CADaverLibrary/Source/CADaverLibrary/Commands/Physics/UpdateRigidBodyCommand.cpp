#include "Commands/Physics/UpdateRigidBodyCommand.h"

#include "Database/Asset/Resource/RigidBodyResource.h"
#include "Database/Database.h"

UpdateRigidBodyCommand::UpdateRigidBodyCommand() {}

UpdateRigidBodyCommand::~UpdateRigidBodyCommand() {}

std::string UpdateRigidBodyCommand::getType() const
{
    return "UpdateRigidBody";
}

int UpdateRigidBodyCommand::getVersion() const
{
    return 1;
}

std::string UpdateRigidBodyCommand::getDescription() const
{
    return "Command: UpdateRigidBody\n"
           "Version: 1\n"
           "Purpose: Updates properties of an existing RigidBodyResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
           "  \"isStatic\": <bool>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateRigidBody\",\n"
           "  \"version\": 1\n"
           "}";
}

void UpdateRigidBodyCommand::setInput(const Polyglot::Node& input)
{
    asset       = CADacomb::GUID(input["asset"].asString());
    newIsStatic = input["isStatic"].asBool();
}

nlohmann::json UpdateRigidBodyCommand::execute(Database& database)
{
    std::shared_ptr<RigidBodyResource> body = std::dynamic_pointer_cast<RigidBodyResource>(database.getProject().getAsset(asset));
    if (!body)
    {
        return createErrorResponse("AssetNotFound", "RigidBodyResource not found: " + asset.toString());
    }

    previousIsStatic = body->isStatic();
    body->setStatic(newIsStatic);
    executed = true;

    return createResponse();
}

bool UpdateRigidBodyCommand::isUndoable() const
{
    return executed;
}

void UpdateRigidBodyCommand::undo(Database& database)
{
    std::shared_ptr<RigidBodyResource> body = std::dynamic_pointer_cast<RigidBodyResource>(database.getProject().getAsset(asset));
    if (body)
    {
        body->setStatic(previousIsStatic);
    }
}

void UpdateRigidBodyCommand::redo(Database& database)
{
    std::shared_ptr<RigidBodyResource> body = std::dynamic_pointer_cast<RigidBodyResource>(database.getProject().getAsset(asset));
    if (body)
    {
        body->setStatic(newIsStatic);
    }
}

size_t UpdateRigidBodyCommand::getUndoSize() const
{
    return sizeof(UpdateRigidBodyCommand);
}
