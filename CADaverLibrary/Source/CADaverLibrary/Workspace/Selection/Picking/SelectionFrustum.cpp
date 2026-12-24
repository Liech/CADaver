#include "Workspace/Selection/Picking/SelectionFrustum.h"

#include <algorithm>
#include "CADacomb/Core/Util/AABB3.h"
#include <array>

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
    bool v0Inside = true;
    bool v1Inside = true;
    bool v2Inside = true;

    for (const glm::dvec4& plane : planes)
    {
        double d0 = plane.x * v0.x + plane.y * v0.y + plane.z * v0.z + plane.w;
        double d1 = plane.x * v1.x + plane.y * v1.y + plane.z * v1.z + plane.w;
        double d2 = plane.x * v2.x + plane.y * v2.y + plane.z * v2.z + plane.w;

        if (d0 < 0.0 && d1 < 0.0 && d2 < 0.0)
        {
            return false;
        }

        if (d0 < 0.0)
        {
            v0Inside = false;
        }
        if (d1 < 0.0)
        {
            v1Inside = false;
        }
        if (d2 < 0.0)
        {
            v2Inside = false;
        }
    }

    if (v0Inside || v1Inside || v2Inside)
    {
        return true;
    }

    std::array<glm::dvec3, 12> polygon;
    std::array<glm::dvec3, 12> clipped;
    polygon[0]          = v0;
    polygon[1]          = v1;
    polygon[2]          = v2;
    size_t polygonCount = 3;

    for (const glm::dvec4& plane : planes)
    {
        size_t clippedCount = 0;
        if (polygonCount == 0)
        {
            return false;
        }

        for (size_t i = 0; i < polygonCount; i++)
        {
            const glm::dvec3& current = polygon[i];
            const glm::dvec3& next    = polygon[(i + 1) % polygonCount];

            double dCur  = plane.x * current.x + plane.y * current.y + plane.z * current.z + plane.w;
            double dNext = plane.x * next.x + plane.y * next.y + plane.z * next.z + plane.w;

            bool curInside  = (dCur >= 0.0);
            bool nextInside = (dNext >= 0.0);

            if (curInside && clippedCount < clipped.size())
            {
                clipped[clippedCount++] = current;
            }

            if (curInside != nextInside && clippedCount < clipped.size())
            {
                double denom = dCur - dNext;
                if (glm::abs(denom) > 1e-12)
                {
                    double t                = dCur / denom;
                    clipped[clippedCount++] = current + t * (next - current);
                }
            }
        }

        polygon.swap(clipped);
        polygonCount = clippedCount;
    }

    return polygonCount > 0;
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
    planes[4] = row3 + row2;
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
    glm::dmat4 proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, -20.0, 20.0);

    SelectionFrustum frustum(proj * view, glm::dvec2(-0.5, -0.5), glm::dvec2(0.5, 0.5));

    CHECK(frustum.containsPoint(glm::dvec3(0.0, 0.0, 0.0)));
    CHECK(frustum.containsPoint(glm::dvec3(0.0, 0.0, 2.0)));
    CHECK_FALSE(frustum.containsPoint(glm::dvec3(1.5, 0.0, 0.0)));

    CHECK(frustum.classifyAABB(CADacomb::AABB3(glm::dvec3(-0.5, -0.5, -0.5), glm::dvec3(0.5, 0.5, 0.5))) == FrustumContainment::Inside);
    CHECK(frustum.classifyAABB(CADacomb::AABB3(glm::dvec3(0.5, -0.5, -0.5), glm::dvec3(1.5, 0.5, 0.5))) == FrustumContainment::Intersecting);
    CHECK(frustum.classifyAABB(CADacomb::AABB3(glm::dvec3(1.2, -0.5, -0.5), glm::dvec3(1.8, 0.5, 0.5))) == FrustumContainment::Outside);

    CHECK(frustum.containsTriangle(glm::dvec3(-0.2, -0.2, 0.0), glm::dvec3(0.2, -0.2, 0.0), glm::dvec3(0.0, 0.2, 0.0)));
    CHECK_FALSE(frustum.containsTriangle(glm::dvec3(-0.2, -0.2, 0.0), glm::dvec3(1.5, -0.2, 0.0), glm::dvec3(0.0, 0.2, 0.0)));
    CHECK(frustum.intersectsTriangle(glm::dvec3(-0.2, -0.2, 0.0), glm::dvec3(1.5, -0.2, 0.0), glm::dvec3(0.0, 0.2, 0.0)));
    CHECK_FALSE(frustum.intersectsTriangle(glm::dvec3(1.2, -0.2, 0.0), glm::dvec3(1.8, -0.2, 0.0), glm::dvec3(1.5, 0.2, 0.0)));
}

TEST_CASE("SelectionFrustum/PerspectiveCameraInsideAABB")
{
    glm::dmat4 view = glm::lookAt(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 0.0, -1.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4 proj = glm::perspective(glm::radians(60.0), 1.0, 0.1, 100.0);
    proj[1][1] *= -1.0;

    SelectionFrustum frustum(proj * view, glm::dvec2(-0.5, -0.5), glm::dvec2(0.5, 0.5));
    CADacomb::AABB3  largeBox(glm::dvec3(-10.0, -10.0, -10.0), glm::dvec3(10.0, 10.0, 10.0));

    CHECK(frustum.classifyAABB(largeBox) == FrustumContainment::Intersecting);
    CHECK(frustum.containsPoint(glm::dvec3(0.0, 0.0, -2.0)));
    CHECK_FALSE(frustum.containsPoint(glm::dvec3(0.0, 0.0, 2.0)));
}
#endif
