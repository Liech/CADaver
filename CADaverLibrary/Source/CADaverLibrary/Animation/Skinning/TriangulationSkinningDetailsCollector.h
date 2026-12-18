#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight vertex count and bone count details for TriangulationSkinningResource.
class TriangulationSkinningDetailsCollector : public AssetDetailsCollector
{
  public:
    TriangulationSkinningDetailsCollector();
    virtual ~TriangulationSkinningDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
