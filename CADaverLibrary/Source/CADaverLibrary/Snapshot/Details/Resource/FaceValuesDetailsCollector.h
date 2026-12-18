#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight face count and value count details for FaceValuesResource.
class FaceValuesDetailsCollector : public AssetDetailsCollector
{
  public:
    FaceValuesDetailsCollector();
    virtual ~FaceValuesDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
