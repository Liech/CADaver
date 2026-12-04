#include "Database/Asset/TextureAsset.h"

#include "CADacomb/Scene/SceneGraph/Port/TextureTargetPort.h"

#include <stdexcept>

TextureAsset::TextureAsset() {}

TextureAsset::~TextureAsset() {}

std::string TextureAsset::getType() const
{
    return "Texture";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> TextureAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = Asset::createPorts();
    ports.push_back(std::make_unique<CADacomb::SceneGraph::TextureTargetPort>());
    return ports;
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

nlohmann::json TextureAsset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    json["AssetData"] = {
        {   "Version",                            1 },
        { "WorldSize", { worldSize.x, worldSize.y } }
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

    const nlohmann::json& sizeJson = assetData.at("WorldSize");
    worldSize                      = glm::dvec2(sizeJson.at(0).get<double>(), sizeJson.at(1).get<double>());

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextureAsset/PortsAndWorldSize")
{
    TextureAsset asset;
    CHECK(asset.getType() == "Texture");

    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = asset.createPorts();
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

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);

    TextureAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AlbedoPlane");
    CHECK(restored.getWorldSize().x == Catch::Approx(5.0));
    CHECK(restored.getWorldSize().y == Catch::Approx(2.5));
}
#endif
