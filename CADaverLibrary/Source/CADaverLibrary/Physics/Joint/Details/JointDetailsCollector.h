#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight preset, swing type, and enabled state details for JointAsset.
class JointDetailsCollector : public AssetDetailsCollector
{
  public:
    JointDetailsCollector();
    virtual ~JointDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
