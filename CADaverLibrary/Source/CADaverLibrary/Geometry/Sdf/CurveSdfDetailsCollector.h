#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight formula expression, sample count, and linked curve count details for CurveSdfAsset.
class CurveSdfDetailsCollector : public AssetDetailsCollector
{
  public:
    CurveSdfDetailsCollector();
    virtual ~CurveSdfDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
    void populate(const Asset& asset, const Database& database, Polyglot::Node& target) const override;
};
