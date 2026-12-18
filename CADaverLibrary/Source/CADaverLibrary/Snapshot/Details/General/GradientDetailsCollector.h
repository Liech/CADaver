#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight stop count and normalized sparkline samples for GradientAsset.
class GradientDetailsCollector : public AssetDetailsCollector
{
  public:
    GradientDetailsCollector();
    virtual ~GradientDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
