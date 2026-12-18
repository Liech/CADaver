#include "Snapshot/Details/Resource/RigidBodyDetailsCollector.h"

#include "Database/Asset/Resource/RigidBodyResource.h"

RigidBodyDetailsCollector::RigidBodyDetailsCollector() {}

RigidBodyDetailsCollector::~RigidBodyDetailsCollector() {}

void RigidBodyDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& body   = static_cast<const RigidBodyResource&>(asset);
    target["isStatic"] = body.isStatic();
}
