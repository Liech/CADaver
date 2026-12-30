#include "Region/BoxRegionAsset.h"
#include <functional>
#include <map>

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Region/BoxRegionSourcePort.h"
#include "Region/Ports/VolumeTargetPort.h"

#include <cassert>
#include <glm/glm.hpp>

BoxRegionAsset::BoxRegionAsset()
  : bounds(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(1.0, 1.0, 1.0))
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<BoxRegionSourcePort>());
    addPort(std::make_unique<VolumeTargetPort>());
}

BoxRegionAsset::~BoxRegionAsset() {}

std::string BoxRegionAsset::getType() const
{
    return "BoxRegion";
}

std::string BoxRegionAsset::getDescription() const
{
    return "Asset: BoxRegion\nPurpose: Orientable 3D bounding box region (local AABB3 combined with SceneGraph transform) for manual bake bounds, clipping, and spatial domains.";
}

size_t BoxRegionAsset::getSizeInBytes() const
{
    return sizeof(BoxRegionAsset) + getName().capacity();
}

const CADacomb::AABB3& BoxRegionAsset::getBounds() const
{
    return bounds;
}

void BoxRegionAsset::setBounds(const CADacomb::AABB3& newBounds)
{
    glm::dvec3 lo = glm::min(newBounds.getMin(), newBounds.getMax());
    glm::dvec3 hi = glm::max(newBounds.getMin(), newBounds.getMax());
    bounds        = CADacomb::AABB3(lo, hi);
    markModified();
}

nlohmann::json BoxRegionAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json    json  = Asset::toJson(resourceStore);
    const glm::dvec3& minPt = bounds.getMin();
    const glm::dvec3& maxPt = bounds.getMax();
    json["AssetData"]       = {
        { "Version",                             1 },
        {     "Min", { minPt.x, minPt.y, minPt.z } },
        {     "Max", { maxPt.x, maxPt.y, maxPt.z } }
    };
    return json;
}

void BoxRegionAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    const nlohmann::json& minJson = assetData.at("Min");
    const nlohmann::json& maxJson = assetData.at("Max");
    glm::dvec3            minPt(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>());
    glm::dvec3            maxPt(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>());
    bounds = CADacomb::AABB3(glm::min(minPt, maxPt), glm::max(minPt, maxPt));
    markModified();
}

Polyglot::Node BoxRegionAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getBounds"]                          = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          const glm::dvec3&                     minPt = bounds.getMin();
          const glm::dvec3&                     maxPt = bounds.getMax();
          std::map<std::string, Polyglot::Node> result;
          result["min"] = Polyglot::Node(nlohmann::json::array({ minPt.x, minPt.y, minPt.z }));
          result["max"] = Polyglot::Node(nlohmann::json::array({ maxPt.x, maxPt.y, maxPt.z }));
          return Polyglot::Node(result);
      });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("BoxRegionAsset/JsonRoundTrip")
{
    BoxRegionAsset original;
    original.setName("RibcageBounds");
    original.setBounds(CADacomb::AABB3(glm::dvec3(-2.0, -3.0, -4.0), glm::dvec3(5.0, 6.0, 7.0)));

    CHECK(original.getType() == "BoxRegion");
    CHECK(original.getPorts().size() == 4);
    CHECK(original.getSizeInBytes() >= sizeof(BoxRegionAsset));

    bool hasVolumeTarget         = false;
    bool hasCollisionShapeTarget = false;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : original.getPorts())
    {
        if (port->getClassName() == "VolumeTargetPort")
        {
            hasVolumeTarget = true;
        }
        if (port->getClassName() == "CollisionShapeTargetPort")
        {
            hasCollisionShapeTarget = true;
        }
    }
    CHECK(hasVolumeTarget);
    CHECK_FALSE(hasCollisionShapeTarget);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    BoxRegionAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "RibcageBounds");
    CHECK(restored.getBounds().getMin().x == Catch::Approx(-2.0));
    CHECK(restored.getBounds().getMin().y == Catch::Approx(-3.0));
    CHECK(restored.getBounds().getMin().z == Catch::Approx(-4.0));
    CHECK(restored.getBounds().getMax().x == Catch::Approx(5.0));
    CHECK(restored.getBounds().getMax().y == Catch::Approx(6.0));
    CHECK(restored.getBounds().getMax().z == Catch::Approx(7.0));
}
#endif
