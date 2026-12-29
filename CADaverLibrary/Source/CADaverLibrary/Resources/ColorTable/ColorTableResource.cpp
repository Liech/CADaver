#include "Resources/ColorTable/ColorTableResource.h"
#include <cassert>
#include <functional>
#include <map>

#include "Resources/ColorTable/ColorTableSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

ColorTableResource::ColorTableResource()
{
    addPort(std::make_unique<ColorTableSourcePort>());
}

ColorTableResource::~ColorTableResource() {}

std::string ColorTableResource::getType() const
{
    return "ColorTableResource";
}

std::string ColorTableResource::getDescription() const
{
    return "Asset: ColorTableResource\nPurpose: Color table for multi-colored volumes. Stores a color table mapping indices to colors, used e.g. by 8-bit voxel assets.";
}

size_t ColorTableResource::getSizeInBytes() const
{
    size_t size = sizeof(ColorTableResource);
    size += getName().capacity();
    size += colorTable.getColors().capacity() * sizeof(CADacomb::Interpolation::Color);
    return size;
}

const CADacomb::Interpolation::ColorTable& ColorTableResource::getColorTable() const
{
    return colorTable;
}

void ColorTableResource::setColorTable(const CADacomb::Interpolation::ColorTable& newColorTable)
{
    colorTable = newColorTable;
    markModified();
}

nlohmann::json ColorTableResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {    "Version",                   1 },
        { "ColorTable", colorTable.toJson() }
    };
    return json;
}

void ColorTableResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    colorTable = CADacomb::Interpolation::ColorTable::fromJson(assetData.at("ColorTable"));
    markModified();
}

Polyglot::Node ColorTableResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getColorTable"]                      = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(colorTable.toJson()); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ColorTableResource/JsonRoundTrip")
{
    ColorTableResource original;
    original.setName("VoxelPalette");
    original.setColorTable(CADacomb::Interpolation::ColorTable(
      { CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f), CADacomb::Interpolation::Color(1.0f, 0.25f, 0.5f, 1.0f), CADacomb::Interpolation::Color::fromHex("#33AAFF") }));

    CHECK(original.getType() == "ColorTableResource");
    CHECK(original.getPorts().size() == 1);
    CHECK(original.getColorTable().getSize() == 3);
    CHECK(original.getSizeInBytes() > sizeof(ColorTableResource));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    ColorTableResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "VoxelPalette");
    REQUIRE(restored.getColorTable().getSize() == 3);
    CHECK(restored.getColorTable().getColor(1).r == Catch::Approx(1.0f));
    CHECK(restored.getColorTable().getColor(1).g == Catch::Approx(0.25f));
    CHECK(restored.getColorTable().getColor(1).b == Catch::Approx(0.5f));
    CHECK(restored.getColorTable().getColor(2).b == Catch::Approx(original.getColorTable().getColor(2).b));
}
#endif
