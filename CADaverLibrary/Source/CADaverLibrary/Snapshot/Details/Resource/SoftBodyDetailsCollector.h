#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight simulation mode and mass details for SoftBodyResource.
class SoftBodyDetailsCollector : public AssetDetailsCollector
{
  public:
    SoftBodyDetailsCollector();
    virtual ~SoftBodyDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
