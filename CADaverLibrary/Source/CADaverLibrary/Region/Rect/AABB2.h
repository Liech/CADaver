#pragma once

#include "CADacomb/Core/Util/AABB3.h"

#include <glm/glm.hpp>

// Axis-aligned 2D bounding box defined by minimum and maximum XY corners.
class AABB2 final
{
  public:
    AABB2();
    AABB2(const glm::dvec2& minPoint, const glm::dvec2& maxPoint);
    virtual ~AABB2();

    const glm::dvec2& getMin() const;
    const glm::dvec2& getMax() const;
    void              setMin(const glm::dvec2& minPoint);
    void              setMax(const glm::dvec2& maxPoint);

    glm::dvec2      getSize() const;
    glm::dvec2      getCenter() const;
    CADacomb::AABB3 toAABB3(double zPadding) const;

    bool contains(const glm::dvec2& point) const;
    bool contains(const AABB2& other) const;
    bool intersects(const AABB2& other) const;

    void expand(const glm::dvec2& point);
    void expand(const AABB2& other);

  private:
    glm::dvec2 minPoint{ 0.0 };
    glm::dvec2 maxPoint{ 0.0 };
};
