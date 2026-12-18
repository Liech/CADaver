#include "Snapshot/Details/Joint/JointMotorDetailsCollector.h"

#include "Database/Asset/Joint/JointMotorResource.h"

JointMotorDetailsCollector::JointMotorDetailsCollector() {}

JointMotorDetailsCollector::~JointMotorDetailsCollector() {}

void JointMotorDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& res          = static_cast<const JointMotorResource&>(asset);
    target["axis"]           = CADacomb::Physics::toString(res.getAxis());
    target["mode"]           = CADacomb::Physics::toString(res.getMotor().getMode());
    target["targetPosition"] = res.getMotor().getTargetPosition();
    target["targetVelocity"] = res.getMotor().getTargetVelocity();
}
