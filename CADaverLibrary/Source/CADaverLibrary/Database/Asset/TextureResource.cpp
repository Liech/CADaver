#include "Database/Asset/TextureResource.h"

#include "CADacomb/Scene/SceneGraph/Port/TextureSourcePort.h"

#include <stdexcept>

TextureResource::TextureResource()
  : texture(std::make_shared<CADacomb::Texture::Texture>())
{
}

TextureResource::~TextureResource() {}

std::string TextureResource::getType() const
{
    return "TextureResource";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> TextureResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<CADacomb::SceneGraph::TextureSourcePort>());
    return ports;
}

size_t TextureResource::getSizeInBytes() const
{
    size_t total = sizeof(TextureResource);
    if (texture)
    {
        total += texture->getByteSize();
    }
    return total;
}

const CADacomb::Texture::Texture& TextureResource::getTexture() const
{
    return *texture;
}

CADacomb::Texture::Texture& TextureResource::getTexture()
{
    return *texture;
}

void TextureResource::setTexture(std::shared_ptr<CADacomb::Texture::Texture> newTexture)
{
    texture = std::move(newTexture);
    markModified();
}

nlohmann::json TextureResource::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (texture && !texture->isEmpty())
    {
        std::vector<uint8_t> bytes = texture->encodeToPngMemory();
        resourceKey                = resourceStore.write(getId().toString() + ".png", bytes);
    }

    json["AssetData"] = {
        {     "Version",           1 },
        { "ResourceKey", resourceKey }
    };
    return json;
}

void TextureResource::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported TextureResource version");
    }

    std::string resourceKey = assetData.at("ResourceKey").get<std::string>();
    if (!resourceKey.empty())
    {
        std::vector<uint8_t>                        bytes  = resourceStore.read(resourceKey);
        std::shared_ptr<CADacomb::Texture::Texture> loaded = std::make_shared<CADacomb::Texture::Texture>(CADacomb::Texture::Texture::loadFromMemory(bytes));
        if (loaded->isEmpty())
        {
            throw std::runtime_error("Failed to decode PNG resource: " + resourceKey);
        }
        texture = std::move(loaded);
    }
    else
    {
        texture = std::make_shared<CADacomb::Texture::Texture>();
    }

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextureResource/PortsAndJsonRoundTrip")
{
    TextureResource original;
    original.setName("AlbedoMap");
    CHECK(original.getType() == "TextureResource");

    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = original.createPorts();
    REQUIRE(ports.size() == 1);
    CHECK(ports[0]->getClassName() == "TextureSourcePort");
    CHECK(ports[0]->getType() == "Texture");
    CHECK(ports[0]->getMaxAttachments() == 0);

    auto tex = std::make_shared<CADacomb::Texture::Texture>(4, 2, glm::u8vec4(10, 20, 30, 255));
    tex->setPixel(3, 1, glm::u8vec4(200, 150, 100, 255));
    original.setTexture(tex);

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".png"));

    TextureResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AlbedoMap");
    CHECK(restored.getTexture().getWidth() == 4);
    CHECK(restored.getTexture().getHeight() == 2);
    CHECK(restored.getTexture().getPixel(3, 1) == glm::u8vec4(200, 150, 100, 255));
}
#endif
