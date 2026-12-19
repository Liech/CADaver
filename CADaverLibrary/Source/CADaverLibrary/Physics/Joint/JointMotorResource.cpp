#include "Physics/Joint/JointMotorResource.h"
#include <cassert>

#include "Physics/Joint/Ports/JointMotorSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

JointMotorResource::JointMotorResource() {}

JointMotorResource::JointMotorResource(CADacomb::Physics::JointAxis axisInput)
  : axis(axisInput)
{
}

JointMotorResource::~JointMotorResource() {}

std::string JointMotorResource::getType() const
{
    return "JointMotorResource";
}

std::string JointMotorResource::getDescription() const
{
    return "Asset: JointMotorResource\nPurpose: Joint axis motor. Defines a per-axis actuator motor (target and drive parameters) for the linked JointAsset.";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> JointMotorResource::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<JointMotorSourcePort>());
    return ports;
}

size_t JointMotorResource::getSizeInBytes() const
{
    return sizeof(JointMotorResource) + getName().capacity();
}

bool JointMotorResource::hasVisualRepresentation() const
{
    return false;
}

CADacomb::Physics::JointAxis JointMotorResource::getAxis() const
{
    return axis;
}

void JointMotorResource::setAxis(CADacomb::Physics::JointAxis newAxis)
{
    axis = newAxis;
    markModified();
}

const CADacomb::Physics::JointMotor& JointMotorResource::getMotor() const
{
    return motor;
}

void JointMotorResource::setMotor(const CADacomb::Physics::JointMotor& newMotor)
{
    motor = newMotor;
    markModified();
}

nlohmann::json JointMotorResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {        "Version",                                            1 },
        {           "Axis",            CADacomb::Physics::toString(axis) },
        {           "Mode", CADacomb::Physics::toString(motor.getMode()) },
        { "TargetPosition",                    motor.getTargetPosition() },
        { "TargetVelocity",                    motor.getTargetVelocity() },
        {      "Stiffness",                         motor.getStiffness() },
        {        "Damping",                           motor.getDamping() },
        {       "MaxForce",                          motor.getMaxForce() }
    };
    return json;
}

void JointMotorResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    axis = CADacomb::Physics::jointAxisFromString(assetData.at("Axis").get<std::string>());
    motor.setMode(CADacomb::Physics::jointMotorModeFromString(assetData.at("Mode").get<std::string>()));
    motor.setTargetPosition(assetData.at("TargetPosition").get<double>());
    motor.setTargetVelocity(assetData.at("TargetVelocity").get<double>());
    motor.setStiffness(assetData.at("Stiffness").get<double>());
    motor.setDamping(assetData.at("Damping").get<double>());
    motor.setMaxForce(assetData.at("MaxForce").get<double>());
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("JointMotorResource/JsonRoundTrip")
{
    JointMotorResource original(CADacomb::Physics::JointAxis::LinearX);
    original.setName("PistonDrive");
    original.setMotor(CADacomb::Physics::JointMotor::makePosition(0.75, 500.0, 40.0, 1200.0));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    JointMotorResource restored;
    restored.fromJson(json, store);
    CHECK(restored.getAxis() == CADacomb::Physics::JointAxis::LinearX);
    CHECK(restored.getMotor().getMode() == CADacomb::Physics::JointMotorMode::Position);
    CHECK(restored.getMotor().getTargetPosition() == Catch::Approx(0.75));
    CHECK(restored.getMotor().getStiffness() == Catch::Approx(500.0));
}
#endif
