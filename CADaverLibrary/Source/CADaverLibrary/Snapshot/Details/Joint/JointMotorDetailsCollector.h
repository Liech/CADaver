#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight axis, mode, and target value details for JointMotorResource.
class JointMotorDetailsCollector : public AssetDetailsCollector
{
  public:
    JointMotorDetailsCollector();
    virtual ~JointMotorDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
