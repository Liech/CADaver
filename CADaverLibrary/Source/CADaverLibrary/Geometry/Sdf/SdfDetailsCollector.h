#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight formula expression details for SdfAsset.
class SdfDetailsCollector : public AssetDetailsCollector
{
  public:
    SdfDetailsCollector();
    virtual ~SdfDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
