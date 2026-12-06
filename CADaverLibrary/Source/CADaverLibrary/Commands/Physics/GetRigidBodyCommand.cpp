#include "Commands/Physics/GetRigidBodyCommand.h"

#include "Database/Asset/Resource/RigidBodyResource.h"
#include "Database/Database.h"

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
           "Purpose: Retrieves properties of a RigidBodyResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"isStatic\": <bool>\n"
           "}";
}

void GetRigidBodyCommand::setInput(const Polyglot::Node& input)
{
    asset = CADacomb::GUID(input["asset"].asString());
}

nlohmann::json GetRigidBodyCommand::execute(Database& database)
{
    std::shared_ptr<RigidBodyResource> body = std::dynamic_pointer_cast<RigidBodyResource>(database.getProject().getAsset(asset));
    if (!body)
    {
        return createErrorResponse("AssetNotFound", "RigidBodyResource not found: " + asset.toString());
    }

    return createResponse({
      {    "asset", body->getId().toString() },
      {     "name",          body->getName() },
      { "isStatic",         body->isStatic() }
    });
}
