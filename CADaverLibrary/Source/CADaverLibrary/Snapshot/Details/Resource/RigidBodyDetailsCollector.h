#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight static flag details for RigidBodyResource.
class RigidBodyDetailsCollector : public AssetDetailsCollector
{
  public:
    RigidBodyDetailsCollector();
    virtual ~RigidBodyDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
