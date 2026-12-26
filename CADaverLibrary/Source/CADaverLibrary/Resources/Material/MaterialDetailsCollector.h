#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight color and table index details for MaterialResource.
class MaterialDetailsCollector : public AssetDetailsCollector
{
  public:
    MaterialDetailsCollector();
    virtual ~MaterialDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
