#include "Physics/CollisionShape/CollisionShapeDetailsCollector.h"

#include "Physics/CollisionShape/CollisionShapeResource.h"

CollisionShapeDetailsCollector::CollisionShapeDetailsCollector() {}

CollisionShapeDetailsCollector::~CollisionShapeDetailsCollector() {}

void CollisionShapeDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& shape     = static_cast<const CollisionShapeResource&>(asset);
    target["friction"]    = shape.getFriction();
    target["restitution"] = shape.getRestitution();
}
