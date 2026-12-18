#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight corner count and triangle count details for UVResource.
class UVDetailsCollector : public AssetDetailsCollector
{
  public:
    UVDetailsCollector();
    virtual ~UVDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
