#pragma once

#include "CADacomb/Core/Util/AABB3.h"
#include "Core/IO/AssetSaver.h"

// Saves an SdfResource to a versioned JSON file or byte stream callback, exporting its standalone Slang formula and bounds.
class SdfAssetSaver final : public AssetSaver
{
  public:
    SdfAssetSaver();
    explicit SdfAssetSaver(const CADacomb::AABB3& bounds);
    virtual ~SdfAssetSaver();

    virtual bool save(const Asset& asset, const Polyglot::Node& destination) const override;

  private:
    CADacomb::AABB3 explicitBounds;
    bool            hasExplicitBounds = false;
};
