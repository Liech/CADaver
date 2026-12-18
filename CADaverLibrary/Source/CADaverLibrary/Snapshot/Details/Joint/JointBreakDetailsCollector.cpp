#include "Snapshot/Details/Joint/JointBreakDetailsCollector.h"

#include "Database/Asset/Joint/JointBreakResource.h"

JointBreakDetailsCollector::JointBreakDetailsCollector() {}

JointBreakDetailsCollector::~JointBreakDetailsCollector() {}

void JointBreakDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& res     = static_cast<const JointBreakResource&>(asset);
    target["enabled"]   = res.getBreakConfig().isEnabled();
    target["maxForce"]  = res.getBreakConfig().getMaxForce();
    target["maxTorque"] = res.getBreakConfig().getMaxTorque();
}
