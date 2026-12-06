#include "Commands/Physics/Joint/Get/GetJointLimitCommand.h"

#include "Database/Asset/Joint/JointLimitResource.h"
#include "Database/Database.h"

GetJointLimitCommand::GetJointLimitCommand() {}

GetJointLimitCommand::~GetJointLimitCommand() {}

std::string GetJointLimitCommand::getType() const
{
    return "GetJointLimit";
}

int GetJointLimitCommand::getVersion() const
{
    return 1;
}

std::string GetJointLimitCommand::getDescription() const
{
    return "Command: GetJointLimit\nVersion: 1\nPurpose: Returns axis, hard/soft limits, and friction of a JointLimitResource.";
}

void GetJointLimitCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["asset"].asString());
}

nlohmann::json GetJointLimitCommand::execute(Database& database)
{
    auto res = std::dynamic_pointer_cast<JointLimitResource>(database.getProject().getAsset(assetGuid));
    if (!res)
    {
        return createErrorResponse("NotFound", "JointLimitResource not found");
    }

    return createResponse({
      {         "asset",                                    res->getId().toString() },
      {          "name",                                             res->getName() },
      {          "axis",                CADacomb::Physics::toString(res->getAxis()) },
      {      "hardMode", CADacomb::Physics::toString(res->getHardLimit().getMode()) },
      {       "hardMin",                               res->getHardLimit().getMin() },
      {       "hardMax",                               res->getHardLimit().getMax() },
      {   "softEnabled",                            res->getSoftLimit().isEnabled() },
      {       "softMin",                               res->getSoftLimit().getMin() },
      {       "softMax",                               res->getSoftLimit().getMax() },
      { "softStiffness",                         res->getSoftLimit().getStiffness() },
      {   "softDamping",                           res->getSoftLimit().getDamping() },
      {      "friction",                                         res->getFriction() }
    });
}
