#include "Region/BoxRegionDetailsCollector.h"

#include "Region/BoxRegionAsset.h"

#include <vector>

BoxRegionDetailsCollector::BoxRegionDetailsCollector() {}

BoxRegionDetailsCollector::~BoxRegionDetailsCollector() {}

void BoxRegionDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto&            boxAsset = static_cast<const BoxRegionAsset&>(asset);
    const CADacomb::AABB3& bounds   = boxAsset.getBounds();
    const glm::dvec3&      minPt    = bounds.getMin();
    const glm::dvec3&      maxPt    = bounds.getMax();
    glm::dvec3             size     = bounds.getSize();

    target["min"]  = std::vector<Polyglot::Node>{ minPt.x, minPt.y, minPt.z };
    target["max"]  = std::vector<Polyglot::Node>{ maxPt.x, maxPt.y, maxPt.z };
    target["size"] = std::vector<Polyglot::Node>{ size.x, size.y, size.z };
}
