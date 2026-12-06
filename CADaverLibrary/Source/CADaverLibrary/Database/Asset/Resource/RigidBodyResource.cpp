#include "Database/Asset/Resource/RigidBodyResource.h"

#include "Database/Port/Source/PhysicsSourcePort.h"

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

nlohmann::json RigidBodyResource::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {  "Version",          1 },
        { "isStatic", staticBody }
    };
    return json;
}

void RigidBodyResource::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported RigidBodyResource version");
    }

    staticBody = assetData.at("isStatic").get<bool>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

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

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);

    RigidBodyResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "StaticBody");
    CHECK(restored.isStatic() == true);
}
#endif
