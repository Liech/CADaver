#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight formula expression, sample count, and linked curve count details for CurveSdfAsset.
class CurveSdfDetailsCollector : public AssetDetailsCollector
{
  public:
    CurveSdfDetailsCollector();
    virtual ~CurveSdfDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
