#include "Physics/Joint/JointAsset.h"
#include <cassert>
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"

#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Physics/Joint/Ports/JointBreakTargetPort.h"
#include "Physics/Joint/Ports/JointLimitTargetPort.h"
#include "Physics/Joint/Ports/JointMotorTargetPort.h"
#include "Physics/Joint/SingleBasePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

JointAsset::JointAsset() {}

JointAsset::JointAsset(CADacomb::Physics::JointPreset presetInput)
  : preset(presetInput)
{
    if (preset == CADacomb::Physics::JointPreset::SwingTwistCone)
    {
        swingType = CADacomb::Physics::JointSwingType::Cone;
    }
}

JointAsset::~JointAsset() {}

std::string JointAsset::getType() const
{
    return "Joint";
}

std::string JointAsset::getDescription() const
{
    return "Asset: Joint\nPurpose: Articulated physics joint. Spatial asset connecting two bodies via Base ports (Attach or Link) with linkable limit, motor and break resources.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> JointAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;

    auto originPort = std::make_unique<CADacomb::SceneGraph::OriginPort>();
    originPort->setName("Origin");
    ports.push_back(std::move(originPort));

    ports.push_back(std::make_unique<SingleBasePort>());
    ports.push_back(std::make_unique<JointLimitTargetPort>());
    ports.push_back(std::make_unique<JointMotorTargetPort>());
    ports.push_back(std::make_unique<JointBreakTargetPort>());
    return ports;
}

bool JointAsset::canConnect(const CADacomb::SceneGraph::PortConnection& connection, const CADacomb::Scene::Asset&) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  node  = getSceneNode().lock();
    if (!graph || !node)
    {
        return true;
    }

    CADacomb::GUID myPortId;
    if (connection.getParentNodeId() == getId())
    {
        myPortId = connection.getParentPortId();
    }
    else if (connection.getChildNodeId() == getId())
    {
        myPortId = connection.getChildPortId();
    }
    else
    {
        return true;
    }

    std::shared_ptr<const CADacomb::SceneGraph::Port> port = node->getPort(myPortId).lock();
    if (port && port->getClassName() == "SingleBasePort")
    {
        return graph->getConnections(getId(), myPortId).empty();
    }
    return true;
}

size_t JointAsset::getSizeInBytes() const
{
    return sizeof(JointAsset) + getName().capacity();
}

CADacomb::Physics::JointPreset JointAsset::getPreset() const
{
    return preset;
}

void JointAsset::setPreset(CADacomb::Physics::JointPreset newPreset)
{
    preset = newPreset;
    if (preset == CADacomb::Physics::JointPreset::SwingTwistCone)
    {
        swingType = CADacomb::Physics::JointSwingType::Cone;
    }
    markModified();
}

CADacomb::Physics::JointSwingType JointAsset::getSwingType() const
{
    return swingType;
}

void JointAsset::setSwingType(CADacomb::Physics::JointSwingType newSwingType)
{
    swingType = newSwingType;
    markModified();
}

bool JointAsset::isEnabled() const
{
    return enabled;
}

void JointAsset::setEnabled(bool newEnabled)
{
    enabled = newEnabled;
    markModified();
}

nlohmann::json JointAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {   "Version",                                      1 },
        {    "Preset",    CADacomb::Physics::toString(preset) },
        { "SwingType", CADacomb::Physics::toString(swingType) },
        {   "Enabled",                                enabled }
    };
    return json;
}

void JointAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    preset    = CADacomb::Physics::jointPresetFromString(assetData.at("Preset").get<std::string>());
    swingType = CADacomb::Physics::jointSwingTypeFromString(assetData.at("SwingType").get<std::string>());
    enabled   = assetData.at("Enabled").get<bool>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("JointAsset/PortsAndJsonRoundTrip")
{
    JointAsset original(CADacomb::Physics::JointPreset::Hinge);
    original.setName("ElbowJoint");
    original.setSwingType(CADacomb::Physics::JointSwingType::Cone);
    original.setEnabled(false);

    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = original.createPorts();
    REQUIRE(ports.size() == 5);
    CHECK(ports[0]->getClassName() == "OriginPort");
    CHECK(ports[0]->getType() == "Base");
    CHECK(ports[1]->getClassName() == "SingleBasePort");
    CHECK(ports[1]->getType() == "Base");
    CHECK(ports[1]->getMaxAttachments() == 1);
    CHECK(ports[1]->getMaxLinks() == 1);
    CHECK(ports[2]->getClassName() == "JointLimitTargetPort");
    CHECK(ports[3]->getClassName() == "JointMotorTargetPort");
    CHECK(ports[4]->getClassName() == "JointBreakTargetPort");

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    JointAsset restored;
    restored.fromJson(json, store);
    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "ElbowJoint");
    CHECK(restored.getPreset() == CADacomb::Physics::JointPreset::Hinge);
    CHECK(restored.getSwingType() == CADacomb::Physics::JointSwingType::Cone);
    CHECK_FALSE(restored.isEnabled());
}
#endif
