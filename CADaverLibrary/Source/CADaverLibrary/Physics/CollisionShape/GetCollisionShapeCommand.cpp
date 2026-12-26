#include "Physics/CollisionShape/GetCollisionShapeCommand.h"

#include "Core/Database/Database.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"

GetCollisionShapeCommand::GetCollisionShapeCommand() {}

GetCollisionShapeCommand::~GetCollisionShapeCommand() {}

std::string GetCollisionShapeCommand::getType() const
{
    return "GetCollisionShape";
}

int GetCollisionShapeCommand::getVersion() const
{
    return 1;
}

std::string GetCollisionShapeCommand::getDescription() const
{
    return "Command: GetCollisionShape\n"
           "Version: 1\n"
           "Purpose: Queries the friction and restitution stored in a CollisionShapeResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetCollisionShape\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetCollisionShape\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"friction\": <double>,\n"
           "  \"restitution\": <double>\n"
           "}";
}

bool GetCollisionShapeCommand::isReadOnly() const
{
    return true;
}

void GetCollisionShapeCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetCollisionShapeCommand::execute(Database& database)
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

    return createResponse({
      {   "assetGuid",    assetGuid.toString() },
      {    "friction",    shape->getFriction() },
      { "restitution", shape->getRestitution() }
    });
}
