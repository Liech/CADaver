#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight triangle count, vertex count, and mesh color details for TriangulationAsset.
class TriangulationDetailsCollector : public AssetDetailsCollector
{
  public:
    TriangulationDetailsCollector();
    virtual ~TriangulationDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
