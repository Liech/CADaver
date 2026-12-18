#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight kind, control point count, and closed state details for CurveAsset.
class CurveDetailsCollector : public AssetDetailsCollector
{
  public:
    CurveDetailsCollector();
    virtual ~CurveDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
