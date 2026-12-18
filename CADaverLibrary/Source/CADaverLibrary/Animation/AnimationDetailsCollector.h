#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight track count, duration, and looping details for AnimationResource.
class AnimationDetailsCollector : public AssetDetailsCollector
{
  public:
    AnimationDetailsCollector();
    virtual ~AnimationDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
