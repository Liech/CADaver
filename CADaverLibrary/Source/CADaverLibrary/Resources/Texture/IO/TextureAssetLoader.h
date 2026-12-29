#pragma once

#include "Core/IO/AssetLoader.h"

// Loads a PNG image source into a TextureAsset.
class TextureAssetLoader final : public AssetLoader
{
  public:
    TextureAssetLoader();
    virtual ~TextureAssetLoader();

    std::shared_ptr<Asset>              load(const std::string& name, const Polyglot::Node& source) const override;
    std::vector<std::shared_ptr<Asset>> loadBundle(const std::string& name, const Polyglot::Node& source) const override;
};
