#pragma once

#include <glm/glm.hpp>
#include <utility>
#include <vector>

// Cached local-space geometry for a single selected CAD B-Rep face used to generate fast extrusion previews.
class CadExtrudePreviewFaceCache final
{
  public:
    CadExtrudePreviewFaceCache();
    virtual ~CadExtrudePreviewFaceCache();

    void setNormalLocal(const glm::vec3& normal);
    void addTriangle(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& normal);
    void addBoundaryEdge(const glm::vec3& p0, const glm::vec3& p1);

    const glm::vec3&                                    getNormalLocal() const;
    const std::vector<glm::vec3>&                       getTrianglePositions() const;
    const std::vector<glm::vec3>&                       getTriangleNormals() const;
    const std::vector<std::pair<glm::vec3, glm::vec3>>& getBoundaryEdges() const;

  private:
    glm::vec3                                    normalLocal = glm::vec3(0.0f, 0.0f, 1.0f);
    std::vector<glm::vec3>                       trianglePositions;
    std::vector<glm::vec3>                       triangleNormals;
    std::vector<std::pair<glm::vec3, glm::vec3>> boundaryEdges;
};
