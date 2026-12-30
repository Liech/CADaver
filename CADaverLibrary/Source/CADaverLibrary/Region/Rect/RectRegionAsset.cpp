#include "Region/Rect/RectRegionAsset.h"

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Region/Ports/PlanarTargetPort.h"
#include "Region/Rect/RectRegionSourcePort.h"

#include <cassert>
#include <functional>
#include <glm/glm.hpp>
#include <map>

RectRegionAsset::RectRegionAsset()
  : bounds(glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0))
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<RectRegionSourcePort>());
    addPort(std::make_unique<PlanarTargetPort>());
}

RectRegionAsset::~RectRegionAsset() {}

std::string RectRegionAsset::getType() const
{
    return "RectRegion";
}

std::string RectRegionAsset::getDescription() const
{
    return "Asset: RectRegion\nPurpose: Orientable 2D rectangular region (local AABB2 combined with SceneGraph transform) hosting linked planar resources such as textures and vector graphics.";
}

size_t RectRegionAsset::getSizeInBytes() const
{
    return sizeof(RectRegionAsset) + getName().capacity();
}

const AABB2& RectRegionAsset::getBounds() const
{
    return bounds;
}

void RectRegionAsset::setBounds(const AABB2& newBounds)
{
    glm::dvec2 lo = glm::min(newBounds.getMin(), newBounds.getMax());
    glm::dvec2 hi = glm::max(newBounds.getMin(), newBounds.getMax());
    bounds        = AABB2(lo, hi);
    markModified();
}

nlohmann::json RectRegionAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json    json  = Asset::toJson(resourceStore);
    const glm::dvec2& minPt = bounds.getMin();
    const glm::dvec2& maxPt = bounds.getMax();
    json["AssetData"]       = {
        { "Version",                    1 },
        {     "Min", { minPt.x, minPt.y } },
        {     "Max", { maxPt.x, maxPt.y } }
    };
    return json;
}

void RectRegionAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    const nlohmann::json& minJson = assetData.at("Min");
    const nlohmann::json& maxJson = assetData.at("Max");
    glm::dvec2            minPt(minJson.at(0).get<double>(), minJson.at(1).get<double>());
    glm::dvec2            maxPt(maxJson.at(0).get<double>(), maxJson.at(1).get<double>());
    bounds = AABB2(glm::min(minPt, maxPt), glm::max(minPt, maxPt));
    markModified();
}

Polyglot::Node RectRegionAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getBounds"]                          = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          const glm::dvec2&                     minPt = bounds.getMin();
          const glm::dvec2&                     maxPt = bounds.getMax();
          std::map<std::string, Polyglot::Node> result;
          result["min"] = Polyglot::Node(nlohmann::json::array({ minPt.x, minPt.y }));
          result["max"] = Polyglot::Node(nlohmann::json::array({ maxPt.x, maxPt.y }));
          return Polyglot::Node(result);
      });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("RectRegionAsset/JsonRoundTrip")
{
    RectRegionAsset original;
    original.setName("SlicePlane");
    original.setBounds(AABB2(glm::dvec2(-2.0, -3.0), glm::dvec2(5.0, 6.0)));

    CHECK(original.getType() == "RectRegion");
    CHECK(original.getPorts().size() == 4);
    CHECK(original.getSizeInBytes() >= sizeof(RectRegionAsset));

    bool hasPlanarTarget     = false;
    bool hasRectRegionSource = false;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : original.getPorts())
    {
        if (port->getClassName() == "PlanarTargetPort")
        {
            hasPlanarTarget = true;
        }
        if (port->getClassName() == "RectRegionSourcePort")
        {
            hasRectRegionSource = true;
        }
    }
    CHECK(hasPlanarTarget);
    CHECK(hasRectRegionSource);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    RectRegionAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "SlicePlane");
    CHECK(restored.getBounds().getMin().x == Catch::Approx(-2.0));
    CHECK(restored.getBounds().getMin().y == Catch::Approx(-3.0));
    CHECK(restored.getBounds().getMax().x == Catch::Approx(5.0));
    CHECK(restored.getBounds().getMax().y == Catch::Approx(6.0));
}
#endif
