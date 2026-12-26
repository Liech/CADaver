#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight friction and restitution details for CollisionShapeResource.
class CollisionShapeDetailsCollector : public AssetDetailsCollector
{
  public:
    CollisionShapeDetailsCollector();
    virtual ~CollisionShapeDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
