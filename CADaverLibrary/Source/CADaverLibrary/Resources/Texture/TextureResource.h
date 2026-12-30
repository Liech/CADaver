#pragma once

#include "CADacomb/Texture/Texture.h"
#include "Core/Database/Asset.h"

#include <memory>
#include <string>
#include <vector>

// Headless 2D texture resource without spatial Attach ports, linked to 3D meshes via TextureSourcePort and to RectRegionAsset via PlanarSourcePort.
class TextureResource final : public Asset
{
  public:
    TextureResource();
    virtual ~TextureResource();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    const CADacomb::Texture::Texture& getTexture() const;
    CADacomb::Texture::Texture&       getTexture();
    void                              setTexture(std::shared_ptr<CADacomb::Texture::Texture> texture);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

  private:
    std::shared_ptr<CADacomb::Texture::Texture> texture;
};
