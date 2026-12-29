#pragma once

#include "Core/Database/AssetDetailsCollector.h"

// Collects lightweight bounds (min, max, size) details for BoxRegionAsset.
class BoxRegionDetailsCollector : public AssetDetailsCollector
{
  public:
    BoxRegionDetailsCollector();
    virtual ~BoxRegionDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
