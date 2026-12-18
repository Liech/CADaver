#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight world dimensions, linked texture metadata, and thumbnail preview for TextureAsset.
class TextureDetailsCollector : public AssetDetailsCollector
{
  public:
    TextureDetailsCollector();
    virtual ~TextureDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
