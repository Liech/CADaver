#include "Physics/Joint/Commands/Get/GetJointBreakCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointBreakResource.h"

GetJointBreakCommand::GetJointBreakCommand() {}

GetJointBreakCommand::~GetJointBreakCommand() {}

std::string GetJointBreakCommand::getType() const
{
    return "GetJointBreak";
}

int GetJointBreakCommand::getVersion() const
{
    return 1;
}

std::string GetJointBreakCommand::getDescription() const
{
    return "Command: GetJointBreak\nVersion: 1\nPurpose: Returns force and torque break thresholds of a JointBreakResource.";
}

bool GetJointBreakCommand::isReadOnly() const
{
    return true;
}

void GetJointBreakCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["asset"].asString());
}

Polyglot::Node GetJointBreakCommand::execute(Database& database)
{
    auto res = std::dynamic_pointer_cast<JointBreakResource>(database.getProject().getAsset(assetGuid));
    if (!res)
    {
        return createErrorResponse("NotFound", "JointBreakResource not found");
    }

    return createResponse({
      {     "asset",              res->getId().toString() },
      {      "name",                       res->getName() },
      {   "enabled",    res->getBreakConfig().isEnabled() },
      {  "maxForce",  res->getBreakConfig().getMaxForce() },
      { "maxTorque", res->getBreakConfig().getMaxTorque() }
    });
}
