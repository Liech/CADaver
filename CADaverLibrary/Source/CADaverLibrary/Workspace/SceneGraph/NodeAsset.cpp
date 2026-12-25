#include "Workspace/SceneGraph/NodeAsset.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"

#include <cassert>
#include <stdexcept>

NodeAsset::NodeAsset()
{
    setName("Node");

    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);
}

NodeAsset::~NodeAsset() {}

std::string NodeAsset::getType() const
{
    return "Node";
}

std::string NodeAsset::getDescription() const
{
    return "Asset: Node\nPurpose: Empty transform node. Empty spatial node providing Origin and Children Base ports for grouping and anchoring other assets.";
}

size_t NodeAsset::getSizeInBytes() const
{
    return sizeof(NodeAsset);
}

nlohmann::json NodeAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version", 1 }
    };
    return json;
}

void NodeAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("NodeAsset/TypePortsAndJsonRoundTrip")
{
    NodeAsset node;
    node.setName("Anchor");

    CHECK(node.getType() == "Node");
    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = node.getPorts();
    REQUIRE(ports.size() == 2);
    CHECK(ports[0]->getName() == "Origin");
    CHECK(ports[1]->getName() == "Children");

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = node.toJson(store);
    NodeAsset                     restored;
    restored.fromJson(json, store);
    CHECK(restored.getId() == node.getId());
    CHECK(restored.getName() == "Anchor");
}
#endif
