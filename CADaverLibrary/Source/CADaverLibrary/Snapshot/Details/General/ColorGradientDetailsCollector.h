#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight stop count and sampled color ramp preview details for ColorGradientAsset.
class ColorGradientDetailsCollector : public AssetDetailsCollector
{
  public:
    ColorGradientDetailsCollector();
    virtual ~ColorGradientDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
