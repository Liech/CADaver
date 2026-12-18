#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight scalar value details for ConstantNumberAsset.
class ConstantNumberDetailsCollector : public AssetDetailsCollector
{
  public:
    ConstantNumberDetailsCollector();
    virtual ~ConstantNumberDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
