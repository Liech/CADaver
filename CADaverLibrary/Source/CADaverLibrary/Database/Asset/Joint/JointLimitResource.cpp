#include "Database/Asset/Joint/JointLimitResource.h"

#include "Database/Port/Joint/JointLimitSourcePort.h"

#include <algorithm>
#include <stdexcept>

JointLimitResource::JointLimitResource() {}

JointLimitResource::JointLimitResource(CADacomb::Physics::JointAxis axisInput)
  : axis(axisInput)
{
}

JointLimitResource::~JointLimitResource() {}

std::string JointLimitResource::getType() const
{
    return "JointLimitResource";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> JointLimitResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<JointLimitSourcePort>());
    return ports;
}

size_t JointLimitResource::getSizeInBytes() const
{
    return sizeof(JointLimitResource) + getName().capacity();
}

bool JointLimitResource::hasVisualRepresentation() const
{
    return false;
}

CADacomb::Physics::JointAxis JointLimitResource::getAxis() const
{
    return axis;
}

void JointLimitResource::setAxis(CADacomb::Physics::JointAxis newAxis)
{
    axis = newAxis;
    markModified();
}

const CADacomb::Physics::HardLimit& JointLimitResource::getHardLimit() const
{
    return hardLimit;
}

void JointLimitResource::setHardLimit(const CADacomb::Physics::HardLimit& newHardLimit)
{
    hardLimit = newHardLimit;
    markModified();
}

const CADacomb::Physics::SoftLimit& JointLimitResource::getSoftLimit() const
{
    return softLimit;
}

void JointLimitResource::setSoftLimit(const CADacomb::Physics::SoftLimit& newSoftLimit)
{
    softLimit = newSoftLimit;
    markModified();
}

double JointLimitResource::getFriction() const
{
    return friction;
}

void JointLimitResource::setFriction(double newFriction)
{
    friction = std::max(0.0, newFriction);
    markModified();
}

nlohmann::json JointLimitResource::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {       "Version",                                                1 },
        {          "Axis",                CADacomb::Physics::toString(axis) },
        {      "HardMode", CADacomb::Physics::toString(hardLimit.getMode()) },
        {       "HardMin",                               hardLimit.getMin() },
        {       "HardMax",                               hardLimit.getMax() },
        {   "SoftEnabled",                            softLimit.isEnabled() },
        {       "SoftMin",                               softLimit.getMin() },
        {       "SoftMax",                               softLimit.getMax() },
        { "SoftStiffness",                         softLimit.getStiffness() },
        {   "SoftDamping",                           softLimit.getDamping() },
        {      "Friction",                                         friction }
    };
    return json;
}

void JointLimitResource::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported JointLimitResource version");
    }

    axis      = CADacomb::Physics::jointAxisFromString(assetData.at("Axis").get<std::string>());
    hardLimit = CADacomb::Physics::HardLimit(
      CADacomb::Physics::jointDofModeFromString(assetData.at("HardMode").get<std::string>()), assetData.at("HardMin").get<double>(), assetData.at("HardMax").get<double>());

    softLimit.setEnabled(assetData.at("SoftEnabled").get<bool>());
    softLimit.setMin(assetData.at("SoftMin").get<double>());
    softLimit.setMax(assetData.at("SoftMax").get<double>());
    softLimit.setStiffness(assetData.at("SoftStiffness").get<double>());
    softLimit.setDamping(assetData.at("SoftDamping").get<double>());
    friction = assetData.at("Friction").get<double>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("JointLimitResource/JsonRoundTrip")
{
    JointLimitResource original(CADacomb::Physics::JointAxis::AngularZ);
    original.setName("ElbowLimit");
    original.setHardLimit(CADacomb::Physics::HardLimit::makeLimited(-1.0, 1.2));
    original.setSoftLimit(CADacomb::Physics::SoftLimit(-0.5, 0.8, 30.0, 4.0));
    original.setFriction(1.5);

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);

    JointLimitResource restored;
    restored.fromJson(json, store);
    CHECK(restored.getAxis() == CADacomb::Physics::JointAxis::AngularZ);
    CHECK(restored.getHardLimit().getMode() == CADacomb::Physics::JointDofMode::Limited);
    CHECK(restored.getHardLimit().getMax() == Catch::Approx(1.2));
    CHECK(restored.getSoftLimit().isEnabled());
    CHECK(restored.getSoftLimit().getStiffness() == Catch::Approx(30.0));
    CHECK(restored.getFriction() == Catch::Approx(1.5));
}
#endif
