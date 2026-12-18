#pragma once

#include "Snapshot/Details/AssetDetailsCollector.h"

// Collects lightweight dimensions and thumbnail preview details for TextureResource.
class TextureResourceDetailsCollector : public AssetDetailsCollector
{
  public:
    TextureResourceDetailsCollector();
    virtual ~TextureResourceDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
