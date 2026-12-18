#include "Snapshot/Details/Geometry/TriangulationDetailsCollector.h"

#include "Database/Asset/Geometry/TriangulationAsset.h"

#include <vector>

TriangulationDetailsCollector::TriangulationDetailsCollector() {}

TriangulationDetailsCollector::~TriangulationDetailsCollector() {}

void TriangulationDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto&                    triAsset = static_cast<const TriangulationAsset&>(asset);
    const CADacomb::Triangulation& tri      = triAsset.getTriangulation();
    const glm::vec3&               color    = triAsset.getMeshColor();
    target["triangleCount"]                 = tri.indices.size() / 3;
    target["vertexCount"]                   = tri.vertices.size();
    target["meshColor"]                     = std::vector<Polyglot::Node>{ color.r, color.g, color.b };
}
