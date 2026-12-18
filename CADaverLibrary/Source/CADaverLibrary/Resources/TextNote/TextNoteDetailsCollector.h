#pragma once

#include "Core/Snapshot/AssetDetailsCollector.h"

// Collects lightweight text details for TextNoteAsset.
class TextNoteDetailsCollector : public AssetDetailsCollector
{
  public:
    TextNoteDetailsCollector();
    virtual ~TextNoteDetailsCollector();

    void populate(const Asset& asset, const Project& project, Polyglot::Node& target) const override;
};
