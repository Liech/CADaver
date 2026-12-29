#include "Physics/CollisionShape/CollisionShapeResource.h"
#include <functional>
#include <map>

#include "Physics/CollisionShape/CollisionShapeSourcePort.h"

#include <algorithm>
#include <cassert>

CollisionShapeResource::CollisionShapeResource()
{
    addPort(std::make_unique<CollisionShapeSourcePort>());
}

CollisionShapeResource::~CollisionShapeResource() {}

std::string CollisionShapeResource::getType() const
{
    return "CollisionShapeResource";
}

std::string CollisionShapeResource::getDescription() const
{
    return "Asset: CollisionShapeResource\nPurpose: Linkable physics resource defining per-shape surface friction and restitution for collision geometry.";
}

size_t CollisionShapeResource::getSizeInBytes() const
{
    size_t size = sizeof(CollisionShapeResource);
    size += getName().capacity();
    return size;
}

double CollisionShapeResource::getFriction() const
{
    return friction;
}

void CollisionShapeResource::setFriction(double newFriction)
{
    friction = std::max(0.0, newFriction);
    markModified();
}

double CollisionShapeResource::getRestitution() const
{
    return restitution;
}

void CollisionShapeResource::setRestitution(double newRestitution)
{
    restitution = std::clamp(newRestitution, 0.0, 1.0);
    markModified();
}

nlohmann::json CollisionShapeResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {     "Version",           1 },
        {    "Friction",    friction },
        { "Restitution", restitution }
    };
    return json;
}

void CollisionShapeResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    friction    = std::max(0.0, assetData.at("Friction").get<double>());
    restitution = std::clamp(assetData.at("Restitution").get<double>(), 0.0, 1.0);
    markModified();
}

Polyglot::Node CollisionShapeResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getFriction"]                        = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(friction); });
    api["getRestitution"]                     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(restitution); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CollisionShapeResource/JsonRoundTrip")
{
    CollisionShapeResource original;
    original.setName("RubberCollider");
    original.setFriction(0.85);
    original.setRestitution(0.45);

    CHECK(original.getType() == "CollisionShapeResource");
    CHECK(original.getPorts().size() == 1);
    CHECK(original.getFriction() == Catch::Approx(0.85));
    CHECK(original.getRestitution() == Catch::Approx(0.45));
    CHECK(original.getSizeInBytes() >= sizeof(CollisionShapeResource));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    CollisionShapeResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "RubberCollider");
    CHECK(restored.getFriction() == Catch::Approx(0.85));
    CHECK(restored.getRestitution() == Catch::Approx(0.45));
}
#endif
