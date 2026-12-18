#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight axis and hard limit range details for JointLimitResource.
class JointLimitDetailsCollector : public AssetDetailsCollector
{
  public:
    JointLimitDetailsCollector();
    virtual ~JointLimitDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
