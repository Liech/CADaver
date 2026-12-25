#include "Geometry/Cad/CadDetailsCollector.h"

#include "Geometry/Cad/CadAsset.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"

#include <unordered_set>
#include <vector>

CadDetailsCollector::CadDetailsCollector() {}

CadDetailsCollector::~CadDetailsCollector() {}

void CadDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto&                cadAsset    = static_cast<const CadAsset&>(asset);
    const std::vector<size_t>& faceIndices = cadAsset.getTriangleFaceIndices();
    std::unordered_set<size_t> uniqueFaces(faceIndices.begin(), faceIndices.end());
    const glm::vec3&           color = cadAsset.getMeshColor();
    target["faceCount"]              = uniqueFaces.size();
    target["triangleCount"]          = faceIndices.empty() ? (cadAsset.getTriangulation().indices.size() / 3) : faceIndices.size();
    target["meshColor"]              = std::vector<Polyglot::Node>{ color.r, color.g, color.b };
}
