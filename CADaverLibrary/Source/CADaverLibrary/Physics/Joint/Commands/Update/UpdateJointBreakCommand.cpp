#include "Physics/Joint/Commands/Update/UpdateJointBreakCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointBreakResource.h"

UpdateJointBreakCommand::UpdateJointBreakCommand() {}

UpdateJointBreakCommand::~UpdateJointBreakCommand() {}

std::string UpdateJointBreakCommand::getType() const
{
    return "UpdateJointBreak";
}

int UpdateJointBreakCommand::getVersion() const
{
    return 1;
}

std::string UpdateJointBreakCommand::getDescription() const
{
    return "Command: UpdateJointBreak\nVersion: 1\nPurpose: Updates force and torque break thresholds of a JointBreakResource.";
}

bool UpdateJointBreakCommand::isReadOnly() const
{
    return false;
}

void UpdateJointBreakCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["asset"].asString());
    newConfig.setEnabled(input["enabled"].asBool());
    newConfig.setMaxForce(input["maxForce"].asDouble());
    newConfig.setMaxTorque(input["maxTorque"].asDouble());
}

Polyglot::Node UpdateJointBreakCommand::execute(Database& database)
{
    auto res = std::dynamic_pointer_cast<JointBreakResource>(database.getProject().getAsset(assetGuid));
    if (!res)
    {
        return createErrorResponse("NotFound", "JointBreakResource not found");
    }

    oldConfig = res->getBreakConfig();
    res->setBreakConfig(newConfig);
    applied = true;

    return createResponse({
      { "asset", assetGuid.toString() }
    });
}

bool UpdateJointBreakCommand::isUndoable() const
{
    return applied;
}

void UpdateJointBreakCommand::undo(Database& database)
{
    if (auto res = std::dynamic_pointer_cast<JointBreakResource>(database.getProject().getAsset(assetGuid)))
    {
        res->setBreakConfig(oldConfig);
    }
}

void UpdateJointBreakCommand::redo(Database& database)
{
    if (auto res = std::dynamic_pointer_cast<JointBreakResource>(database.getProject().getAsset(assetGuid)))
    {
        res->setBreakConfig(newConfig);
    }
}

size_t UpdateJointBreakCommand::getUndoSize() const
{
    return sizeof(UpdateJointBreakCommand);
}
