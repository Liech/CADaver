#pragma once

#include "Workspace/Selection/Picking/FrustumContainment.h"

#include <array>
#include <glm/glm.hpp>

namespace CADacomb
{
    class AABB3;
}

// Represents a 3D sub-frustum defined by a view-projection matrix and an NDC screen rectangle.
class SelectionFrustum final
{
  public:
    SelectionFrustum();
    SelectionFrustum(const glm::dmat4& viewProjectionMatrix, const glm::dvec2& ndcMin, const glm::dvec2& ndcMax);
    virtual ~SelectionFrustum();

    SelectionFrustum   transformed(const glm::dmat4& modelMatrix) const;
    FrustumContainment classifyAABB(const CADacomb::AABB3& aabb) const;
    bool               containsPoint(const glm::dvec3& point) const;
    bool               intersectsTriangle(const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2) const;
    bool               containsTriangle(const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2) const;

    const glm::dmat4& getViewProjection() const;
    const glm::dvec2& getNdcMin() const;
    const glm::dvec2& getNdcMax() const;

  private:
    void extractPlanes();

    glm::dmat4                viewProjection = glm::dmat4(1.0);
    glm::dvec2                rectNdcMin     = glm::dvec2(-1.0, -1.0);
    glm::dvec2                rectNdcMax     = glm::dvec2(1.0, 1.0);
    std::array<glm::dvec4, 6> planes{};
};
