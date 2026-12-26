#include "Physics/RigidBody/RigidBodyDetailsCollector.h"

#include "Physics/RigidBody/RigidBodyAsset.h"

RigidBodyDetailsCollector::RigidBodyDetailsCollector() {}

RigidBodyDetailsCollector::~RigidBodyDetailsCollector() {}

void RigidBodyDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& body   = static_cast<const RigidBodyAsset&>(asset);
    target["isStatic"] = body.isStatic();
}
