#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight element count, viewBox, and world size details for VectorGraphicsAsset.
class VectorGraphicsDetailsCollector : public AssetDetailsCollector
{
  public:
    VectorGraphicsDetailsCollector();
    virtual ~VectorGraphicsDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
