#include "Physics/Joint/JointBreakResource.h"
#include <cassert>
#include <functional>
#include <map>

#include "Physics/Joint/Ports/JointBreakSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

JointBreakResource::JointBreakResource()
{
    addPort(std::make_unique<JointBreakSourcePort>());
}

JointBreakResource::JointBreakResource(const CADacomb::Physics::JointBreakConfig& breakConfigInput)
  : breakConfig(breakConfigInput)
{
    addPort(std::make_unique<JointBreakSourcePort>());
}

JointBreakResource::~JointBreakResource() {}

std::string JointBreakResource::getType() const
{
    return "JointBreakResource";
}

std::string JointBreakResource::getDescription() const
{
    return "Asset: JointBreakResource\nPurpose: Joint break thresholds. Defines force and torque thresholds at which the linked JointAsset breaks.";
}

size_t JointBreakResource::getSizeInBytes() const
{
    return sizeof(JointBreakResource) + getName().capacity();
}

bool JointBreakResource::hasVisualRepresentation() const
{
    return false;
}

const CADacomb::Physics::JointBreakConfig& JointBreakResource::getBreakConfig() const
{
    return breakConfig;
}

void JointBreakResource::setBreakConfig(const CADacomb::Physics::JointBreakConfig& newBreakConfig)
{
    breakConfig = newBreakConfig;
    markModified();
}

nlohmann::json JointBreakResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {   "Version",                          1 },
        {   "Enabled",    breakConfig.isEnabled() },
        {  "MaxForce",  breakConfig.getMaxForce() },
        { "MaxTorque", breakConfig.getMaxTorque() }
    };
    return json;
}

void JointBreakResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    breakConfig.setEnabled(assetData.at("Enabled").get<bool>());
    breakConfig.setMaxForce(assetData.at("MaxForce").get<double>());
    breakConfig.setMaxTorque(assetData.at("MaxTorque").get<double>());
    markModified();
}

Polyglot::Node JointBreakResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getBreakConfig"]                     = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          std::map<std::string, Polyglot::Node> result;
          result["enabled"]   = breakConfig.isEnabled();
          result["maxForce"]  = breakConfig.getMaxForce();
          result["maxTorque"] = breakConfig.getMaxTorque();
          return Polyglot::Node(result);
      });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("JointBreakResource/JsonRoundTrip")
{
    JointBreakResource original(CADacomb::Physics::JointBreakConfig(250.0, 80.0));
    original.setName("TendonBreak");

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    JointBreakResource restored;
    restored.fromJson(json, store);
    CHECK(restored.getBreakConfig().isEnabled());
    CHECK(restored.getBreakConfig().getMaxForce() == Catch::Approx(250.0));
    CHECK(restored.getBreakConfig().getMaxTorque() == Catch::Approx(80.0));
}
#endif
