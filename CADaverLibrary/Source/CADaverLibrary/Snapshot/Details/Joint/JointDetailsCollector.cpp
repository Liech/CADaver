#include "Snapshot/Details/Joint/JointDetailsCollector.h"

#include "Database/Asset/Joint/JointAsset.h"

JointDetailsCollector::JointDetailsCollector() {}

JointDetailsCollector::~JointDetailsCollector() {}

void JointDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& joint   = static_cast<const JointAsset&>(asset);
    target["preset"]    = CADacomb::Physics::toString(joint.getPreset());
    target["swingType"] = CADacomb::Physics::toString(joint.getSwingType());
    target["enabled"]   = joint.isEnabled();
}
