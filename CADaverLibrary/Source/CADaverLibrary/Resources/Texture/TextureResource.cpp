#include "Resources/Texture/TextureResource.h"
#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include <cassert>
#include <functional>
#include <map>

#include "Region/Ports/PlanarSourcePort.h"
#include "Resources/Texture/TextureSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

TextureResource::TextureResource()
  : texture(std::make_shared<CADacomb::Texture::Texture>())
{
    addPort(std::make_unique<TextureSourcePort>());
    addPort(std::make_unique<PlanarSourcePort>());
}

TextureResource::~TextureResource() {}

std::string TextureResource::getType() const
{
    return "TextureResource";
}

std::string TextureResource::getDescription() const
{
    return "Asset: TextureResource\nPurpose: 2D texture image. Spatially independent 2D texture, linked to 3D meshes via TextureSourcePort or placed in 2D via RectRegionAsset (PlanarSourcePort).";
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

nlohmann::json TextureResource::toJson(CADacomb::ResourceStore& resourceStore) const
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

void TextureResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    std::string          resourceKey = assetData.at("ResourceKey").get<std::string>();
    std::vector<uint8_t> bytes       = resourceStore.read(resourceKey);
    texture                          = std::make_shared<CADacomb::Texture::Texture>(CADacomb::Texture::Texture::loadFromMemory(bytes));
    markModified();
}

Polyglot::Node TextureResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getWidth"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(texture ? texture->getWidth() : 0u)); });
    api["getHeight"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(texture ? texture->getHeight() : 0u)); });
    api["isEmpty"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(!texture || texture->isEmpty()); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextureResource/PortsAndJsonRoundTrip")
{
    TextureResource original;
    original.setName("AlbedoMap");
    CHECK(original.getType() == "TextureResource");

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
    REQUIRE(ports.size() == 2);
    CHECK(ports[0]->getClassName() == "TextureSourcePort");
    CHECK(ports[0]->getType() == "Texture");
    CHECK(ports[0]->getMaxAttachments() == 0);
    CHECK(ports[1]->getClassName() == "PlanarSourcePort");
    CHECK(ports[1]->getType() == "Planar");
    CHECK(ports[1]->getMaxAttachments() == 0);

    auto tex = std::make_shared<CADacomb::Texture::Texture>(4, 2, glm::u8vec4(10, 20, 30, 255));
    tex->setPixel(3, 1, glm::u8vec4(200, 150, 100, 255));
    original.setTexture(tex);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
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
