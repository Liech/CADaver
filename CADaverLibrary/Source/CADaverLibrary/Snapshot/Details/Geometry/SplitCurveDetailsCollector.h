#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight split mode, evaluated curve count, and input signature details for SplitCurveAsset.
class SplitCurveDetailsCollector : public AssetDetailsCollector
{
  public:
    SplitCurveDetailsCollector();
    virtual ~SplitCurveDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
