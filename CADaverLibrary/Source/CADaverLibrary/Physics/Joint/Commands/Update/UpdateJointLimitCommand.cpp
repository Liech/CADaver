#include "Physics/Joint/Commands/Update/UpdateJointLimitCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointLimitResource.h"

UpdateJointLimitCommand::UpdateJointLimitCommand() {}

UpdateJointLimitCommand::~UpdateJointLimitCommand() {}

std::string UpdateJointLimitCommand::getType() const
{
    return "UpdateJointLimit";
}

int UpdateJointLimitCommand::getVersion() const
{
    return 1;
}

std::string UpdateJointLimitCommand::getDescription() const
{
    return "Command: UpdateJointLimit\nVersion: 1\nPurpose: Updates axis, hard/soft limits, and friction of a JointLimitResource.";
}

bool UpdateJointLimitCommand::isReadOnly() const
{
    return false;
}

void UpdateJointLimitCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["asset"].asString());
    newAxis   = CADacomb::Physics::jointAxisFromString(input["axis"].asString());
    newHard   = CADacomb::Physics::HardLimit(CADacomb::Physics::jointDofModeFromString(input["hardMode"].asString()), input["hardMin"].asDouble(), input["hardMax"].asDouble());
    newSoft.setEnabled(input["softEnabled"].asBool());
    newSoft.setMin(input["softMin"].asDouble());
    newSoft.setMax(input["softMax"].asDouble());
    newSoft.setStiffness(input["softStiffness"].asDouble());
    newSoft.setDamping(input["softDamping"].asDouble());
    newFriction = input["friction"].asDouble();
}

Polyglot::Node UpdateJointLimitCommand::execute(Database& database)
{
    auto res = std::dynamic_pointer_cast<JointLimitResource>(database.getProject().getAsset(assetGuid));
    if (!res)
    {
        return createErrorResponse("NotFound", "JointLimitResource not found");
    }

    oldAxis     = res->getAxis();
    oldHard     = res->getHardLimit();
    oldSoft     = res->getSoftLimit();
    oldFriction = res->getFriction();

    res->setAxis(newAxis);
    res->setHardLimit(newHard);
    res->setSoftLimit(newSoft);
    res->setFriction(newFriction);
    applied = true;

    return createResponse({
      { "asset", assetGuid.toString() }
    });
}

bool UpdateJointLimitCommand::isUndoable() const
{
    return applied;
}

void UpdateJointLimitCommand::undo(Database& database)
{
    if (auto res = std::dynamic_pointer_cast<JointLimitResource>(database.getProject().getAsset(assetGuid)))
    {
        res->setAxis(oldAxis);
        res->setHardLimit(oldHard);
        res->setSoftLimit(oldSoft);
        res->setFriction(oldFriction);
    }
}

void UpdateJointLimitCommand::redo(Database& database)
{
    if (auto res = std::dynamic_pointer_cast<JointLimitResource>(database.getProject().getAsset(assetGuid)))
    {
        res->setAxis(newAxis);
        res->setHardLimit(newHard);
        res->setSoftLimit(newSoft);
        res->setFriction(newFriction);
    }
}

size_t UpdateJointLimitCommand::getUndoSize() const
{
    return sizeof(UpdateJointLimitCommand);
}
