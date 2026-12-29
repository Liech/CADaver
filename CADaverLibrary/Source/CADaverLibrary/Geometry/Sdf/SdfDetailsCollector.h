#pragma once

#include "Core/Database/AssetDetailsCollector.h"

namespace CADacomb
{
    class Sdf;
}

class SdfAsset;

// Collects lightweight formula expression and resolved binding details for SdfAsset.
class SdfDetailsCollector : public AssetDetailsCollector
{
  public:
    SdfDetailsCollector();
    virtual ~SdfDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
    void populate(const Asset& asset, const Database& database, Polyglot::Node& target) const override;

    static void           populateBindings(const SdfAsset& sdfAsset, const Database& database, Polyglot::Node& target);
    static Polyglot::Node serializeSdfInputs(const CADacomb::Sdf& sdf);
};
