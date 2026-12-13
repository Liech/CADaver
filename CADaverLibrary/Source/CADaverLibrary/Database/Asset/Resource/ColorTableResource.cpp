#include "Database/Asset/Resource/ColorTableResource.h"

#include "Database/Port/Source/ColorTableSourcePort.h"

#include <stdexcept>

ColorTableResource::ColorTableResource() {}

ColorTableResource::~ColorTableResource() {}

std::string ColorTableResource::getType() const
{
    return "ColorTableResource";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ColorTableResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<ColorTableSourcePort>());
    return ports;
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
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported ColorTableResource version");
    }

    colorTable = CADacomb::Interpolation::ColorTable::fromJson(assetData.at("ColorTable"));
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ColorTableResource/JsonRoundTrip")
{
    ColorTableResource original;
    original.setName("VoxelPalette");
    original.setColorTable(CADacomb::Interpolation::ColorTable(
      { CADacomb::Interpolation::Color(0.0f, 0.0f, 0.0f, 0.0f), CADacomb::Interpolation::Color(1.0f, 0.25f, 0.5f, 1.0f), CADacomb::Interpolation::Color::fromHex("#33AAFF") }));

    CHECK(original.getType() == "ColorTableResource");
    CHECK(original.createPorts().size() == 1);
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
