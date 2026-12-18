#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight color count and swatch preview details for ColorTableResource.
class ColorTableDetailsCollector : public AssetDetailsCollector
{
  public:
    ColorTableDetailsCollector();
    virtual ~ColorTableDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
