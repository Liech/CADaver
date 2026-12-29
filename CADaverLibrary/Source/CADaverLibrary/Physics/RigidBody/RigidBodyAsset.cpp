#include "Physics/RigidBody/RigidBodyAsset.h"
#include <functional>
#include <map>

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"

#include <cassert>

RigidBodyAsset::RigidBodyAsset()
{
    initializePorts();
}

RigidBodyAsset::RigidBodyAsset(bool isStaticInput)
  : staticBody(isStaticInput)
{
    initializePorts();
}

RigidBodyAsset::~RigidBodyAsset() {}

void RigidBodyAsset::initializePorts()
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);
}

std::string RigidBodyAsset::getType() const
{
    return "RigidBody";
}

std::string RigidBodyAsset::getDescription() const
{
    return "Asset: RigidBody\nPurpose: SceneGraph rigid body node collecting attached child assets linked to a CollisionShapeResource into a single or compound physical body.";
}

size_t RigidBodyAsset::getSizeInBytes() const
{
    return sizeof(RigidBodyAsset) + getName().capacity();
}

bool RigidBodyAsset::isStatic() const
{
    return staticBody;
}

void RigidBodyAsset::setStatic(bool isStaticInput)
{
    staticBody = isStaticInput;
    markModified();
}

nlohmann::json RigidBodyAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {  "Version",          1 },
        { "isStatic", staticBody }
    };
    return json;
}

void RigidBodyAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    staticBody = assetData.at("isStatic").get<bool>();
    markModified();
}

Polyglot::Node RigidBodyAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["isStatic"]                           = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(staticBody); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("RigidBodyAsset/PortsAndJsonRoundTrip")
{
    RigidBodyAsset original(true);
    original.setName("StaticBody");
    CHECK(original.getType() == "RigidBody");
    CHECK(original.isStatic() == true);

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
    REQUIRE(ports.size() == 2);
    CHECK(ports[0]->getClassName() == "OriginPort");
    CHECK(ports[1]->getClassName() == "BasePort");

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    RigidBodyAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "StaticBody");
    CHECK(restored.isStatic() == true);
}
#endif
