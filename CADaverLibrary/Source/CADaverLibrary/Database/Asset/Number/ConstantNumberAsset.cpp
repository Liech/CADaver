#include "Database/Asset/Number/ConstantNumberAsset.h"

#include "Database/Port/Number/NumberSourcePort.h"

#include <stdexcept>

ConstantNumberAsset::ConstantNumberAsset() {}

ConstantNumberAsset::~ConstantNumberAsset() {}

std::string ConstantNumberAsset::getType() const
{
    return "ConstantNumber";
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
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported ConstantNumberAsset version");
    }

    value = assetData.at("Value").get<double>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Binary/Storage/MemoryResourceStore.h"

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
