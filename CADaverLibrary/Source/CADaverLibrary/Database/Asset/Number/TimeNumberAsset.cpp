#include "Database/Asset/Number/TimeNumberAsset.h"
#include <cassert>

#include "Database/Port/Number/NumberSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

TimeNumberAsset::TimeNumberAsset() {}

TimeNumberAsset::~TimeNumberAsset() {}

std::string TimeNumberAsset::getType() const
{
    return "TimeNumber";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> TimeNumberAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<NumberSourcePort>());
    return ports;
}

size_t TimeNumberAsset::getSizeInBytes() const
{
    return sizeof(TimeNumberAsset) + getName().capacity();
}

bool TimeNumberAsset::hasVisualRepresentation() const
{
    return false;
}

nlohmann::json TimeNumberAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version", 1 }
    };
    return json;
}

void TimeNumberAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TimeNumberAsset/JsonRoundTrip")
{
    TimeNumberAsset original;
    original.setName("time");

    CHECK(original.getType() == "TimeNumber");
    CHECK_FALSE(original.hasVisualRepresentation());
    REQUIRE(original.createPorts().size() == 1);
    CHECK(original.createPorts()[0]->getClassName() == "NumberSourcePort");

    CADacomb::MemoryResourceStore store;
    nlohmann::json                serialized = original.toJson(store);

    TimeNumberAsset loaded;
    loaded.fromJson(serialized, store);
    CHECK(loaded.getName() == "time");
}
#endif
