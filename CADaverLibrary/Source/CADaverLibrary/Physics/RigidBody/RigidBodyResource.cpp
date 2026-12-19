#include "Physics/RigidBody/RigidBodyResource.h"
#include <cassert>

#include "Physics/PhysicsSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

RigidBodyResource::RigidBodyResource() {}

RigidBodyResource::RigidBodyResource(bool isStaticInput)
  : staticBody(isStaticInput)
{
}

RigidBodyResource::~RigidBodyResource() {}

std::string RigidBodyResource::getType() const
{
    return "RigidBodyResource";
}

std::string RigidBodyResource::getDescription() const
{
    return "Asset: RigidBodyResource\nPurpose: Rigid body physics properties. Provides rigid body properties (e.g. mass and material) 1:1 to a linked asset via a PhysicsSourcePort.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> RigidBodyResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<PhysicsSourcePort>());
    return ports;
}

size_t RigidBodyResource::getSizeInBytes() const
{
    return sizeof(RigidBodyResource);
}

bool RigidBodyResource::hasVisualRepresentation() const
{
    return false;
}

bool RigidBodyResource::isStatic() const
{
    return staticBody;
}

void RigidBodyResource::setStatic(bool isStaticInput)
{
    staticBody = isStaticInput;
    markModified();
}

nlohmann::json RigidBodyResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {  "Version",          1 },
        { "isStatic", staticBody }
    };
    return json;
}

void RigidBodyResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    staticBody = assetData.at("isStatic").get<bool>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("RigidBodyResource/PortsAndJsonRoundTrip")
{
    RigidBodyResource original(true);
    original.setName("StaticBody");
    CHECK(original.getType() == "RigidBodyResource");
    CHECK(original.isStatic() == true);

    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = original.createPorts();
    REQUIRE(ports.size() == 1);
    CHECK(ports[0]->getClassName() == "PhysicsSourcePort");
    CHECK(ports[0]->getType() == "Physics");
    CHECK(ports[0]->getGender() == CADacomb::SceneGraph::PortGender::Male);
    CHECK(ports[0]->getMaxLinks() == 1);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    RigidBodyResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "StaticBody");
    CHECK(restored.isStatic() == true);
}
#endif
