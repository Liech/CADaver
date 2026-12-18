#include "Snapshot/Details/Joint/JointLimitDetailsCollector.h"

#include "Database/Asset/Joint/JointLimitResource.h"

JointLimitDetailsCollector::JointLimitDetailsCollector() {}

JointLimitDetailsCollector::~JointLimitDetailsCollector() {}

void JointLimitDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& res    = static_cast<const JointLimitResource&>(asset);
    target["axis"]     = CADacomb::Physics::toString(res.getAxis());
    target["hardMode"] = CADacomb::Physics::toString(res.getHardLimit().getMode());
    target["hardMin"]  = res.getHardLimit().getMin();
    target["hardMax"]  = res.getHardLimit().getMax();
}
