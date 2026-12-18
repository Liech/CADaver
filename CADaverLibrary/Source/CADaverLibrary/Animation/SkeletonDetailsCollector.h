#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight bone count details for SkeletonAsset.
class SkeletonDetailsCollector : public AssetDetailsCollector
{
  public:
    SkeletonDetailsCollector();
    virtual ~SkeletonDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
