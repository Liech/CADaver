#include "Physics/RigidBody/GetRigidBodyCommand.h"

#include "Core/Database/Database.h"
#include "Physics/RigidBody/RigidBodyAsset.h"

GetRigidBodyCommand::GetRigidBodyCommand() {}

GetRigidBodyCommand::~GetRigidBodyCommand() {}

std::string GetRigidBodyCommand::getType() const
{
    return "GetRigidBody";
}

int GetRigidBodyCommand::getVersion() const
{
    return 1;
}

std::string GetRigidBodyCommand::getDescription() const
{
    return "Command: GetRigidBody\n"
           "Version: 1\n"
           "Purpose: Retrieves properties of a RigidBodyAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"isStatic\": <bool>\n"
           "}";
}

bool GetRigidBodyCommand::isReadOnly() const
{
    return true;
}

void GetRigidBodyCommand::setInput(const Polyglot::Node& input)
{
    asset = CADacomb::GUID(input["asset"].asString());
}

Polyglot::Node GetRigidBodyCommand::execute(Database& database)
{
    std::shared_ptr<RigidBodyAsset> body = std::dynamic_pointer_cast<RigidBodyAsset>(database.getProject().getAsset(asset));
    if (!body)
    {
        return createErrorResponse("AssetNotFound", "RigidBodyAsset not found: " + asset.toString());
    }

    return createResponse({
      {    "asset", body->getId().toString() },
      {     "name",          body->getName() },
      { "isStatic",         body->isStatic() }
    });
}
