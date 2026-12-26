#include "Physics/Joint/Commands/Update/UpdateJointCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointAsset.h"

UpdateJointCommand::UpdateJointCommand() {}

UpdateJointCommand::~UpdateJointCommand() {}

std::string UpdateJointCommand::getType() const
{
    return "UpdateJoint";
}

int UpdateJointCommand::getVersion() const
{
    return 1;
}

std::string UpdateJointCommand::getDescription() const
{
    return "Command: UpdateJoint\nVersion: 1\nPurpose: Updates preset, swingType, and enabled state of a JointAsset.";
}

bool UpdateJointCommand::isReadOnly() const
{
    return false;
}

void UpdateJointCommand::setInput(const Polyglot::Node& input)
{
    assetGuid    = CADacomb::GUID(input["asset"].asString());
    newPreset    = CADacomb::Physics::jointPresetFromString(input["preset"].asString());
    newSwingType = CADacomb::Physics::jointSwingTypeFromString(input["swingType"].asString());
    newEnabled   = input["enabled"].asBool();
}

Polyglot::Node UpdateJointCommand::execute(Database& database)
{
    auto joint = std::dynamic_pointer_cast<JointAsset>(database.getProject().getAsset(assetGuid));
    if (!joint)
    {
        return createErrorResponse("NotFound", "JointAsset not found");
    }

    oldPreset    = joint->getPreset();
    oldSwingType = joint->getSwingType();
    oldEnabled   = joint->isEnabled();

    joint->setPreset(newPreset);
    joint->setSwingType(newSwingType);
    joint->setEnabled(newEnabled);
    applied = true;

    return createResponse({
      { "asset", assetGuid.toString() }
    });
}

bool UpdateJointCommand::isUndoable() const
{
    return applied;
}

void UpdateJointCommand::undo(Database& database)
{
    if (auto joint = std::dynamic_pointer_cast<JointAsset>(database.getProject().getAsset(assetGuid)))
    {
        joint->setPreset(oldPreset);
        joint->setSwingType(oldSwingType);
        joint->setEnabled(oldEnabled);
    }
}

void UpdateJointCommand::redo(Database& database)
{
    if (auto joint = std::dynamic_pointer_cast<JointAsset>(database.getProject().getAsset(assetGuid)))
    {
        joint->setPreset(newPreset);
        joint->setSwingType(newSwingType);
        joint->setEnabled(newEnabled);
    }
}

size_t UpdateJointCommand::getUndoSize() const
{
    return sizeof(UpdateJointCommand);
}
