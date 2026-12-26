#include "Physics/Joint/Commands/Update/UpdateJointMotorCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointMotorResource.h"

UpdateJointMotorCommand::UpdateJointMotorCommand() {}

UpdateJointMotorCommand::~UpdateJointMotorCommand() {}

std::string UpdateJointMotorCommand::getType() const
{
    return "UpdateJointMotor";
}

int UpdateJointMotorCommand::getVersion() const
{
    return 1;
}

std::string UpdateJointMotorCommand::getDescription() const
{
    return "Command: UpdateJointMotor\nVersion: 1\nPurpose: Updates axis and motor parameters of a JointMotorResource.";
}

bool UpdateJointMotorCommand::isReadOnly() const
{
    return false;
}

void UpdateJointMotorCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["asset"].asString());
    newAxis   = CADacomb::Physics::jointAxisFromString(input["axis"].asString());
    newMotor.setMode(CADacomb::Physics::jointMotorModeFromString(input["mode"].asString()));
    newMotor.setTargetPosition(input["targetPosition"].asDouble());
    newMotor.setTargetVelocity(input["targetVelocity"].asDouble());
    newMotor.setStiffness(input["stiffness"].asDouble());
    newMotor.setDamping(input["damping"].asDouble());
    newMotor.setMaxForce(input["maxForce"].asDouble());
}

Polyglot::Node UpdateJointMotorCommand::execute(Database& database)
{
    auto res = std::dynamic_pointer_cast<JointMotorResource>(database.getProject().getAsset(assetGuid));
    if (!res)
    {
        return createErrorResponse("NotFound", "JointMotorResource not found");
    }

    oldAxis  = res->getAxis();
    oldMotor = res->getMotor();

    res->setAxis(newAxis);
    res->setMotor(newMotor);
    applied = true;

    return createResponse({
      { "asset", assetGuid.toString() }
    });
}

bool UpdateJointMotorCommand::isUndoable() const
{
    return applied;
}

void UpdateJointMotorCommand::undo(Database& database)
{
    if (auto res = std::dynamic_pointer_cast<JointMotorResource>(database.getProject().getAsset(assetGuid)))
    {
        res->setAxis(oldAxis);
        res->setMotor(oldMotor);
    }
}

void UpdateJointMotorCommand::redo(Database& database)
{
    if (auto res = std::dynamic_pointer_cast<JointMotorResource>(database.getProject().getAsset(assetGuid)))
    {
        res->setAxis(newAxis);
        res->setMotor(newMotor);
    }
}

size_t UpdateJointMotorCommand::getUndoSize() const
{
    return sizeof(UpdateJointMotorCommand);
}
