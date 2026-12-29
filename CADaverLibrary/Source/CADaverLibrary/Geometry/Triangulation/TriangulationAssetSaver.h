#pragma once

#include "Core/IO/AssetSaver.h"

// Saves a TriangulationAsset to an STL file or byte stream callback.
class TriangulationAssetSaver final : public AssetSaver
{
  public:
    TriangulationAssetSaver();
    virtual ~TriangulationAssetSaver();

    virtual bool save(const Asset& asset, const Polyglot::Node& destination) const override;
};
