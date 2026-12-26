#include "Geometry/Triangulation/TriangulationDetailsCollector.h"

#include "Geometry/Triangulation/TriangulationAsset.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"

#include <vector>

TriangulationDetailsCollector::TriangulationDetailsCollector() {}

TriangulationDetailsCollector::~TriangulationDetailsCollector() {}

void TriangulationDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto&                    triAsset = static_cast<const TriangulationAsset&>(asset);
    const CADacomb::Triangulation& tri      = triAsset.getTriangulation();
    target["triangleCount"]                 = tri.indices.size() / 3;
    target["vertexCount"]                   = tri.vertices.size();
}
