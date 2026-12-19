#include "Resources/Number/ConstantNumberAsset.h"
#include <cassert>

#include "Resources/Number/NumberSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

ConstantNumberAsset::ConstantNumberAsset() {}

ConstantNumberAsset::~ConstantNumberAsset() {}

std::string ConstantNumberAsset::getType() const
{
    return "ConstantNumber";
}

std::string ConstantNumberAsset::getDescription() const
{
    return "Asset: ConstantNumber\nPurpose: Constant scalar number. Link-only asset storing a constant number exposed via a NumberSourcePort.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ConstantNumberAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<NumberSourcePort>());
    return ports;
}

size_t ConstantNumberAsset::getSizeInBytes() const
{
    return sizeof(ConstantNumberAsset) + getName().capacity();
}

bool ConstantNumberAsset::hasVisualRepresentation() const
{
    return false;
}

double ConstantNumberAsset::getValue() const
{
    return value;
}

void ConstantNumberAsset::setValue(double newValue)
{
    value = newValue;
    markModified();
}

nlohmann::json ConstantNumberAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version",     1 },
        {   "Value", value }
    };
    return json;
}

void ConstantNumberAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    value = assetData.at("Value").get<double>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConstantNumberAsset/JsonRoundTrip")
{
    ConstantNumberAsset original;
    original.setName("RadiusScale");
    original.setValue(2.75);

    CHECK(original.getType() == "ConstantNumber");
    CHECK_FALSE(original.hasVisualRepresentation());
    REQUIRE(original.createPorts().size() == 1);
    CHECK(original.createPorts()[0]->getClassName() == "NumberSourcePort");

    CADacomb::MemoryResourceStore store;
    nlohmann::json                serialized = original.toJson(store);

    ConstantNumberAsset loaded;
    loaded.fromJson(serialized, store);
    CHECK(loaded.getName() == "RadiusScale");
    CHECK(loaded.getValue() == Catch::Approx(2.75));
}
#endif
