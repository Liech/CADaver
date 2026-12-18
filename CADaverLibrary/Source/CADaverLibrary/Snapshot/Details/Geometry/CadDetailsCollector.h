#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight face count, triangle count, and mesh color details for CadAsset.
class CadDetailsCollector : public AssetDetailsCollector
{
  public:
    CadDetailsCollector();
    virtual ~CadDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
