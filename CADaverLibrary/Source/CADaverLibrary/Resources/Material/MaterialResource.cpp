#include "Resources/Material/MaterialResource.h"
#include <functional>
#include <map>

#include "Resources/Material/MaterialSourcePort.h"

#include <cassert>

MaterialResource::MaterialResource()
{
    addPort(std::make_unique<MaterialSourcePort>());
}

MaterialResource::~MaterialResource() {}

std::string MaterialResource::getType() const
{
    return "MaterialResource";
}

std::string MaterialResource::getDescription() const
{
    return "Asset: MaterialResource\nPurpose: Material resource storing an RGB display color and an 8-bit table index for renderable assets and baking.";
}

size_t MaterialResource::getSizeInBytes() const
{
    size_t size = sizeof(MaterialResource);
    size += getName().capacity();
    return size;
}

const glm::vec3& MaterialResource::getColor() const
{
    return color;
}

void MaterialResource::setColor(const glm::vec3& newColor)
{
    color = newColor;
    markModified();
}

uint8_t MaterialResource::getIndex() const
{
    return index;
}

void MaterialResource::setIndex(uint8_t newIndex)
{
    index = newIndex;
    markModified();
}

nlohmann::json MaterialResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version",                             1 },
        {   "Color", { color.r, color.g, color.b } },
        {   "Index",       static_cast<int>(index) }
    };
    return json;
}

void MaterialResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    const nlohmann::json& colorJson = assetData.at("Color");
    color                           = glm::vec3(colorJson.at(0).get<float>(), colorJson.at(1).get<float>(), colorJson.at(2).get<float>());
    index                           = static_cast<uint8_t>(assetData.at("Index").get<int>());
    markModified();
}

Polyglot::Node MaterialResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getColor"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(nlohmann::json::array({ color.r, color.g, color.b })); });
    api["getIndex"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(index)); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("MaterialResource/JsonRoundTrip")
{
    MaterialResource original;
    original.setName("BoneMaterial");
    original.setColor(glm::vec3(0.92f, 0.88f, 0.80f));
    original.setIndex(12u);

    CHECK(original.getType() == "MaterialResource");
    CHECK(original.getPorts().size() == 1);
    CHECK(original.getIndex() == 12u);
    CHECK(original.getSizeInBytes() >= sizeof(MaterialResource));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    MaterialResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "BoneMaterial");
    CHECK(restored.getIndex() == 12u);
    CHECK(restored.getColor().r == Catch::Approx(0.92f));
    CHECK(restored.getColor().g == Catch::Approx(0.88f));
    CHECK(restored.getColor().b == Catch::Approx(0.80f));
}
#endif
