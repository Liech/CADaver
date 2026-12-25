#include "Resources/Texture/TextureAsset.h"
#include <cassert>

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Resources/Texture/TextureTargetPort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

TextureAsset::TextureAsset()
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<TextureTargetPort>());
}

TextureAsset::~TextureAsset() {}

std::string TextureAsset::getType() const
{
    return "Texture";
}

std::string TextureAsset::getDescription() const
{
    return "Asset: Texture\nPurpose: Textured 3D quad. Quad in world space that displays a linked TextureResource via a TextureTargetPort.";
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
    return sizeof(TextureAsset);
}

nlohmann::json TextureAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    json["AssetData"] = {
        {   "Version",                            1 },
        { "WorldSize", { worldSize.x, worldSize.y } }
    };
    return json;
}

void TextureAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    const nlohmann::json& sizeJson = assetData.at("WorldSize");
    worldSize                      = glm::dvec2(sizeJson.at(0).get<double>(), sizeJson.at(1).get<double>());

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextureAsset/PortsAndWorldSize")
{
    TextureAsset asset;
    CHECK(asset.getType() == "Texture");

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = asset.getPorts();
    REQUIRE(ports.size() == 3);
    CHECK(ports[0]->getName() == "Origin");
    CHECK(ports[1]->getName() == "Children");
    CHECK(ports[2]->getClassName() == "TextureTargetPort");

    asset.setWorldSize(glm::dvec2(2.0, 1.0));
    CHECK(asset.getWorldSize().x == Catch::Approx(2.0));
    CHECK(asset.getWorldSize().y == Catch::Approx(1.0));
}

TEST_CASE("TextureAsset/JsonRoundTrip")
{
    TextureAsset original;
    original.setName("AlbedoPlane");
    original.setWorldSize(glm::dvec2(5.0, 2.5));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    TextureAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AlbedoPlane");
    CHECK(restored.getWorldSize().x == Catch::Approx(5.0));
    CHECK(restored.getWorldSize().y == Catch::Approx(2.5));
}
#endif
