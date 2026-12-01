#include "Database/Asset/TextureAsset.h"

#include <stdexcept>

TextureAsset::TextureAsset()
  : texture(std::make_shared<CADacomb::Texture::Texture>())
{
}

TextureAsset::~TextureAsset() {}

std::string TextureAsset::getType() const
{
    return "Texture";
}

const CADacomb::Texture::Texture& TextureAsset::getTexture() const
{
    return *texture;
}

CADacomb::Texture::Texture& TextureAsset::getTexture()
{
    return *texture;
}

void TextureAsset::setTexture(std::shared_ptr<CADacomb::Texture::Texture> newTexture)
{
    texture = std::move(newTexture);
    if (texture && texture->getHeight() > 0)
    {
        double aspect = static_cast<double>(texture->getWidth()) / static_cast<double>(texture->getHeight());
        worldSize     = glm::dvec2(aspect, 1.0);
    }
    markModified();
}

const glm::dvec2& TextureAsset::getWorldSize() const
{
    return worldSize;
}

void TextureAsset::setWorldSize(const glm::dvec2& size)
{
    worldSize = size;
    markModified();
}

size_t TextureAsset::getSizeInBytes() const
{
    size_t total = sizeof(TextureAsset);
    if (texture)
    {
        total += texture->getByteSize();
    }
    return total;
}

nlohmann::json TextureAsset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (texture && !texture->isEmpty())
    {
        std::vector<uint8_t> bytes = texture->encodeToPngMemory();
        resourceKey                = resourceStore.write(getId().toString() + ".png", bytes);
    }

    json["AssetData"] = {
        {     "Version",                            1 },
        { "ResourceKey",                  resourceKey },
        {   "WorldSize", { worldSize.x, worldSize.y } }
    };
    return json;
}

void TextureAsset::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported TextureAsset version");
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

    const nlohmann::json& sizeJson = assetData.at("WorldSize");
    worldSize                      = glm::dvec2(sizeJson.at(0).get<double>(), sizeJson.at(1).get<double>());

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextureAsset/PropertiesAndAspectRatio")
{
    TextureAsset asset;
    CHECK(asset.getType() == "Texture");

    auto tex = std::make_shared<CADacomb::Texture::Texture>(8, 4, glm::u8vec4(255, 0, 0, 255));
    asset.setTexture(tex);

    CHECK(asset.getTexture().getWidth() == 8);
    CHECK(asset.getTexture().getHeight() == 4);
    CHECK(asset.getWorldSize().x == Catch::Approx(2.0));
    CHECK(asset.getWorldSize().y == Catch::Approx(1.0));
    CHECK(asset.getSizeInBytes() >= 8 * 4 * 4);
}

TEST_CASE("TextureAsset/JsonRoundTripWithResourceStore")
{
    TextureAsset original;
    original.setName("AlbedoMap");
    auto tex = std::make_shared<CADacomb::Texture::Texture>(4, 2, glm::u8vec4(10, 20, 30, 255));
    tex->setPixel(3, 1, glm::u8vec4(200, 150, 100, 255));
    original.setTexture(tex);
    original.setWorldSize(glm::dvec2(5.0, 2.5));

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".png"));

    TextureAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AlbedoMap");
    CHECK(restored.getTexture().getWidth() == 4);
    CHECK(restored.getTexture().getHeight() == 2);
    CHECK(restored.getTexture().getPixel(3, 1) == glm::u8vec4(200, 150, 100, 255));
    CHECK(restored.getWorldSize().x == Catch::Approx(5.0));
    CHECK(restored.getWorldSize().y == Catch::Approx(2.5));
}
#endif
