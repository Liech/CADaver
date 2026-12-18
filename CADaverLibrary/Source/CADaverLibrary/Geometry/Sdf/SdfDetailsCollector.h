#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

class SdfAsset;

// Collects lightweight formula expression and resolved binding details for SdfAsset.
class SdfDetailsCollector : public AssetDetailsCollector
{
  public:
    SdfDetailsCollector();
    virtual ~SdfDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
    void populate(const Asset& asset, const Database& database, Polyglot::Node& target) const override;

    static void populateBindings(const SdfAsset& sdfAsset, const Database& database, Polyglot::Node& target);
};
