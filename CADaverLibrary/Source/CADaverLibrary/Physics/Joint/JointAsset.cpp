#include "Physics/Joint/JointAsset.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Physics/Joint/Ports/JointBreakTargetPort.h"
#include "Physics/Joint/Ports/JointLimitTargetPort.h"
#include "Physics/Joint/Ports/JointMotorTargetPort.h"
#include "Physics/Joint/SingleBasePort.h"
#include <functional>
#include <map>

#include <cassert>
#include <stdexcept>

JointAsset::JointAsset()
{
    initializePorts();
}

JointAsset::JointAsset(CADacomb::Physics::JointPreset presetInput)
  : preset(presetInput)
{
    if (preset == CADacomb::Physics::JointPreset::SwingTwistCone)
    {
        swingType = CADacomb::Physics::JointSwingType::Cone;
    }
    initializePorts();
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

void JointAsset::initializePorts()
{
    auto originPort = std::make_unique<CADacomb::SceneGraph::OriginPort>();
    originPort->setName("Origin");
    addPort(std::move(originPort));

    addPort(std::make_unique<SingleBasePort>());
    addPort(std::make_unique<JointLimitTargetPort>());
    addPort(std::make_unique<JointMotorTargetPort>());
    addPort(std::make_unique<JointBreakTargetPort>());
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

Polyglot::Node JointAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getPreset"]    = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(CADacomb::Physics::toString(preset)); });
    api["getSwingType"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(CADacomb::Physics::toString(swingType)); });
    api["isEnabled"]    = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(enabled); });
    return Polyglot::Node(api);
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

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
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
