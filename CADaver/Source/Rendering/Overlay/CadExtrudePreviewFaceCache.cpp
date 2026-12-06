#include "Rendering/Overlay/CadExtrudePreviewFaceCache.h"

CadExtrudePreviewFaceCache::CadExtrudePreviewFaceCache() {}

CadExtrudePreviewFaceCache::~CadExtrudePreviewFaceCache() {}

void CadExtrudePreviewFaceCache::setNormalLocal(const glm::vec3& normal)
{
    normalLocal = normal;
}

void CadExtrudePreviewFaceCache::addTriangle(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& normal)
{
    trianglePositions.push_back(p0);
    trianglePositions.push_back(p1);
    trianglePositions.push_back(p2);
    triangleNormals.push_back(normal);
}

void CadExtrudePreviewFaceCache::addBoundaryEdge(const glm::vec3& p0, const glm::vec3& p1)
{
    boundaryEdges.emplace_back(p0, p1);
}

const glm::vec3& CadExtrudePreviewFaceCache::getNormalLocal() const
{
    return normalLocal;
}

const std::vector<glm::vec3>& CadExtrudePreviewFaceCache::getTrianglePositions() const
{
    return trianglePositions;
}

const std::vector<glm::vec3>& CadExtrudePreviewFaceCache::getTriangleNormals() const
{
    return triangleNormals;
}

const std::vector<std::pair<glm::vec3, glm::vec3>>& CadExtrudePreviewFaceCache::getBoundaryEdges() const
{
    return boundaryEdges;
}
