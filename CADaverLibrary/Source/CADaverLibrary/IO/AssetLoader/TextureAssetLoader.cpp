#include "IO/AssetLoader/TextureAssetLoader.h"

#include "CADacomb/Texture/Texture.h"
#include "CADacomb/Util/ProgressBar.h"
#include "Database/Asset/TextureAsset.h"
#include "Database/Asset/TextureResource.h"
#include "Utility/IOValueGrabber.h"

#include <memory>
#include <vector>

TextureAssetLoader::TextureAssetLoader() {}

TextureAssetLoader::~TextureAssetLoader() {}

std::shared_ptr<Asset> TextureAssetLoader::load(const std::string& name, const Polyglot::Node& source) const
{
    CADacomb::ProgressBar bar(3, "Loading PNG texture resource");

    std::vector<uint8_t> bytes = IOValueGrabber::grabBytes(source);
    bar.addProgress(1);

    if (bytes.empty() || bar.isCanceled())
    {
        return nullptr;
    }

    auto texture = std::make_shared<CADacomb::Texture::Texture>(CADacomb::Texture::Texture::loadFromMemory(bytes));
    bar.addProgress(1);

    if (texture->isEmpty() || bar.isCanceled())
    {
        return nullptr;
    }

    auto resource = std::make_shared<TextureResource>();
    resource->setName(name);
    resource->setTexture(texture);

    bar.addProgress(1);
    return resource;
}

std::vector<std::shared_ptr<Asset>> TextureAssetLoader::loadBundle(const std::string& name, const Polyglot::Node& source) const
{
    std::shared_ptr<TextureResource> resource = std::dynamic_pointer_cast<TextureResource>(load(name + " (Texture)", source));
    if (!resource)
    {
        return {};
    }

    auto plane = std::make_shared<TextureAsset>();
    plane->setName(name);
    if (resource->getTexture().getHeight() > 0)
    {
        double aspect = static_cast<double>(resource->getTexture().getWidth()) / static_cast<double>(resource->getTexture().getHeight());
        plane->setWorldSize(glm::dvec2(aspect, 1.0));
    }

    return { plane, resource };
}
