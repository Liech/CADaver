#pragma once

#include "Core/IO/AssetLoader.h"

#include <memory>
#include <string>
#include <vector>

// Loads versioned JSON SDF files or byte streams into a BoxRegionAsset bundled with an SdfResource.
class SdfAssetLoader final : public AssetLoader
{
  public:
    SdfAssetLoader();
    virtual ~SdfAssetLoader();

    virtual std::shared_ptr<Asset>              load(const std::string& name, const Polyglot::Node& source) const override;
    virtual std::vector<std::shared_ptr<Asset>> loadBundle(const std::string& name, const Polyglot::Node& source) const override;
};
