#include "Database/Asset/NodeAsset.h"

#include <stdexcept>

NodeAsset::NodeAsset()
{
    setName("Node");
}

NodeAsset::~NodeAsset() {}

std::string NodeAsset::getType() const
{
    return "Node";
}

size_t NodeAsset::getSizeInBytes() const
{
    return sizeof(NodeAsset);
}

nlohmann::json NodeAsset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version", 1 }
    };
    return json;
}

void NodeAsset::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported NodeAsset version");
    }
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("NodeAsset/TypePortsAndJsonRoundTrip")
{
    NodeAsset node;
    node.setName("Anchor");

    CHECK(node.getType() == "Node");
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = node.createPorts();
    REQUIRE(ports.size() == 2);
    CHECK(ports[0]->getName() == "Origin");
    CHECK(ports[1]->getName() == "Children");

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = node.toJson(store);
    NodeAsset                            restored;
    restored.fromJson(json, store);
    CHECK(restored.getId() == node.getId());
    CHECK(restored.getName() == "Anchor");
}
#endif
