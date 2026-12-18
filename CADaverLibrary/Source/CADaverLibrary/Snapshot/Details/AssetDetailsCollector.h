#pragma once

#include "Polyglot/Node.h"

class Asset;
class Project;

// Abstract base class for asset-type-specific lightweight detail collectors used by GetAssetInfoCommand.
class AssetDetailsCollector
{
  public:
    AssetDetailsCollector();
    virtual ~AssetDetailsCollector();

    virtual void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const = 0;
};
