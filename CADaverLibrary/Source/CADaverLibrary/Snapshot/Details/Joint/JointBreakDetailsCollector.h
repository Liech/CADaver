#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight enabled flag and force/torque break threshold details for JointBreakResource.
class JointBreakDetailsCollector : public AssetDetailsCollector
{
  public:
    JointBreakDetailsCollector();
    virtual ~JointBreakDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
