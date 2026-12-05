#include "Picking/SelectionFrustum.h"

#include <algorithm>
#include <vector>

SelectionFrustum::SelectionFrustum()
{
    extractPlanes();
}

SelectionFrustum::SelectionFrustum(const glm::dmat4& viewProjectionMatrix, const glm::dvec2& ndcMin, const glm::dvec2& ndcMax)
  : viewProjection(viewProjectionMatrix)
  , rectNdcMin(glm::min(ndcMin, ndcMax))
  , rectNdcMax(glm::max(ndcMin, ndcMax))
{
    extractPlanes();
}

SelectionFrustum::~SelectionFrustum() {}

SelectionFrustum SelectionFrustum::transformed(const glm::dmat4& modelMatrix) const
{
    return SelectionFrustum(viewProjection * modelMatrix, rectNdcMin, rectNdcMax);
}

FrustumContainment SelectionFrustum::classifyAABB(const CADacomb::AABB3& aabb) const
{
    const glm::dvec3& minCorner = aabb.getMin();
    const glm::dvec3& maxCorner = aabb.getMax();
    bool              allInside = true;

    for (const glm::dvec4& plane : planes)
    {
        glm::dvec3 pVertex(plane.x >= 0.0 ? maxCorner.x : minCorner.x, plane.y >= 0.0 ? maxCorner.y : minCorner.y, plane.z >= 0.0 ? maxCorner.z : minCorner.z);
        glm::dvec3 nVertex(plane.x >= 0.0 ? minCorner.x : maxCorner.x, plane.y >= 0.0 ? minCorner.y : maxCorner.y, plane.z >= 0.0 ? minCorner.z : maxCorner.z);

        double pDist = plane.x * pVertex.x + plane.y * pVertex.y + plane.z * pVertex.z + plane.w;
        if (pDist < 0.0)
        {
            return FrustumContainment::Outside;
        }

        double nDist = plane.x * nVertex.x + plane.y * nVertex.y + plane.z * nVertex.z + plane.w;
        if (nDist < 0.0)
        {
            allInside = false;
        }
    }

    return allInside ? FrustumContainment::Inside : FrustumContainment::Intersecting;
}

bool SelectionFrustum::containsPoint(const glm::dvec3& point) const
{
    for (const glm::dvec4& plane : planes)
    {
        double dist = plane.x * point.x + plane.y * point.y + plane.z * point.z + plane.w;
        if (dist < 0.0)
        {
            return false;
        }
    }
    return true;
}

bool SelectionFrustum::containsTriangle(const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2) const
{
    return containsPoint(v0) && containsPoint(v1) && containsPoint(v2);
}

bool SelectionFrustum::intersectsTriangle(const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2) const
{
    std::vector<glm::dvec3> polygon = { v0, v1, v2 };
    std::vector<glm::dvec3> clipped;
    clipped.reserve(9);

    for (const glm::dvec4& plane : planes)
    {
        clipped.clear();
        if (polygon.empty())
        {
            return false;
        }

        size_t count = polygon.size();
        for (size_t i = 0; i < count; i++)
        {
            const glm::dvec3& current = polygon[i];
            const glm::dvec3& next    = polygon[(i + 1) % count];

            double dCur  = plane.x * current.x + plane.y * current.y + plane.z * current.z + plane.w;
            double dNext = plane.x * next.x + plane.y * next.y + plane.z * next.z + plane.w;

            bool curInside  = (dCur >= 0.0);
            bool nextInside = (dNext >= 0.0);

            if (curInside)
            {
                clipped.push_back(current);
            }

            if (curInside != nextInside)
            {
                double denom = dCur - dNext;
                if (glm::abs(denom) > 1e-12)
                {
                    double t = dCur / denom;
                    clipped.push_back(current + t * (next - current));
                }
            }
        }

        polygon.swap(clipped);
    }

    return !polygon.empty();
}

const glm::dmat4& SelectionFrustum::getViewProjection() const
{
    return viewProjection;
}

const glm::dvec2& SelectionFrustum::getNdcMin() const
{
    return rectNdcMin;
}

const glm::dvec2& SelectionFrustum::getNdcMax() const
{
    return rectNdcMax;
}

void SelectionFrustum::extractPlanes()
{
    glm::dvec4 row0(viewProjection[0][0], viewProjection[1][0], viewProjection[2][0], viewProjection[3][0]);
    glm::dvec4 row1(viewProjection[0][1], viewProjection[1][1], viewProjection[2][1], viewProjection[3][1]);
    glm::dvec4 row2(viewProjection[0][2], viewProjection[1][2], viewProjection[2][2], viewProjection[3][2]);
    glm::dvec4 row3(viewProjection[0][3], viewProjection[1][3], viewProjection[2][3], viewProjection[3][3]);

    planes[0] = row0 - rectNdcMin.x * row3;
    planes[1] = rectNdcMax.x * row3 - row0;
    planes[2] = row1 - rectNdcMin.y * row3;
    planes[3] = rectNdcMax.y * row3 - row1;
    planes[4] = row2;
    planes[5] = row3 - row2;

    for (glm::dvec4& plane : planes)
    {
        double len = glm::length(glm::dvec3(plane));
        if (len > 1e-12)
        {
            plane /= len;
        }
    }
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("SelectionFrustum/ClassifyAndTriangleContainment")
{
    glm::dmat4 view = glm::lookAt(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4 proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, 0.1, 20.0);
    // Vulkan clip space Z in [0, 1]
    proj[2][2] = -1.0 / (20.0 - 0.1);
    proj[3][2] = -0.1 / (20.0 - 0.1);

    SelectionFrustum frustum(proj * view, glm::dvec2(-0.5, -0.5), glm::dvec2(0.5, 0.5));

    CHECK(frustum.containsPoint(glm::dvec3(0.0, 0.0, 0.0)));
    CHECK_FALSE(frustum.containsPoint(glm::dvec3(1.5, 0.0, 0.0)));

    CHECK(frustum.classifyAABB(CADacomb::AABB3(glm::dvec3(-0.5, -0.5, -0.5), glm::dvec3(0.5, 0.5, 0.5))) == FrustumContainment::Inside);
    CHECK(frustum.classifyAABB(CADacomb::AABB3(glm::dvec3(0.5, -0.5, -0.5), glm::dvec3(1.5, 0.5, 0.5))) == FrustumContainment::Intersecting);
    CHECK(frustum.classifyAABB(CADacomb::AABB3(glm::dvec3(1.2, -0.5, -0.5), glm::dvec3(1.8, 0.5, 0.5))) == FrustumContainment::Outside);

    CHECK(frustum.containsTriangle(glm::dvec3(-0.2, -0.2, 0.0), glm::dvec3(0.2, -0.2, 0.0), glm::dvec3(0.0, 0.2, 0.0)));
    CHECK_FALSE(frustum.containsTriangle(glm::dvec3(-0.2, -0.2, 0.0), glm::dvec3(1.5, -0.2, 0.0), glm::dvec3(0.0, 0.2, 0.0)));
    CHECK(frustum.intersectsTriangle(glm::dvec3(-0.2, -0.2, 0.0), glm::dvec3(1.5, -0.2, 0.0), glm::dvec3(0.0, 0.2, 0.0)));
    CHECK_FALSE(frustum.intersectsTriangle(glm::dvec3(1.2, -0.2, 0.0), glm::dvec3(1.8, -0.2, 0.0), glm::dvec3(1.5, 0.2, 0.0)));
}
#endif
