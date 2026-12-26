#include "Physics/Joint/Commands/Get/GetJointCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointAsset.h"

GetJointCommand::GetJointCommand() {}

GetJointCommand::~GetJointCommand() {}

std::string GetJointCommand::getType() const
{
    return "GetJoint";
}

int GetJointCommand::getVersion() const
{
    return 1;
}

std::string GetJointCommand::getDescription() const
{
    return "Command: GetJoint\nVersion: 1\nPurpose: Returns preset, swingType, and enabled state of a JointAsset.";
}

bool GetJointCommand::isReadOnly() const
{
    return true;
}

void GetJointCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["asset"].asString());
}

Polyglot::Node GetJointCommand::execute(Database& database)
{
    auto joint = std::dynamic_pointer_cast<JointAsset>(database.getProject().getAsset(assetGuid));
    if (!joint)
    {
        return createErrorResponse("NotFound", "JointAsset not found");
    }

    return createResponse({
      {     "asset",                          joint->getId().toString() },
      {      "name",                                   joint->getName() },
      {    "preset",    CADacomb::Physics::toString(joint->getPreset()) },
      { "swingType", CADacomb::Physics::toString(joint->getSwingType()) },
      {   "enabled",                                 joint->isEnabled() }
    });
}
