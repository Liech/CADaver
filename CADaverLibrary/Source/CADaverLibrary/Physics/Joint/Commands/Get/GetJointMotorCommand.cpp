#include "Physics/Joint/Commands/Get/GetJointMotorCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointMotorResource.h"

GetJointMotorCommand::GetJointMotorCommand() {}

GetJointMotorCommand::~GetJointMotorCommand() {}

std::string GetJointMotorCommand::getType() const
{
    return "GetJointMotor";
}

int GetJointMotorCommand::getVersion() const
{
    return 1;
}

std::string GetJointMotorCommand::getDescription() const
{
    return "Command: GetJointMotor\nVersion: 1\nPurpose: Returns axis and actuator parameters of a JointMotorResource.";
}

bool GetJointMotorCommand::isReadOnly() const
{
    return true;
}

void GetJointMotorCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["asset"].asString());
}

Polyglot::Node GetJointMotorCommand::execute(Database& database)
{
    auto res = std::dynamic_pointer_cast<JointMotorResource>(database.getProject().getAsset(assetGuid));
    if (!res)
    {
        return createErrorResponse("NotFound", "JointMotorResource not found");
    }

    return createResponse({
      {          "asset",                                res->getId().toString() },
      {           "name",                                         res->getName() },
      {           "axis",            CADacomb::Physics::toString(res->getAxis()) },
      {           "mode", CADacomb::Physics::toString(res->getMotor().getMode()) },
      { "targetPosition",                    res->getMotor().getTargetPosition() },
      { "targetVelocity",                    res->getMotor().getTargetVelocity() },
      {      "stiffness",                         res->getMotor().getStiffness() },
      {        "damping",                           res->getMotor().getDamping() },
      {       "maxForce",                          res->getMotor().getMaxForce() }
    });
}
