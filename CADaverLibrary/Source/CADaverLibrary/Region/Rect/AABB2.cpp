#include "Region/Rect/AABB2.h"

AABB2::AABB2() {}

AABB2::AABB2(const glm::dvec2& minPoint, const glm::dvec2& maxPoint)
  : minPoint(minPoint)
  , maxPoint(maxPoint)
{
}

AABB2::~AABB2() {}

const glm::dvec2& AABB2::getMin() const
{
    return minPoint;
}

const glm::dvec2& AABB2::getMax() const
{
    return maxPoint;
}

void AABB2::setMin(const glm::dvec2& newMinPoint)
{
    minPoint = newMinPoint;
}

void AABB2::setMax(const glm::dvec2& newMaxPoint)
{
    maxPoint = newMaxPoint;
}

glm::dvec2 AABB2::getSize() const
{
    return maxPoint - minPoint;
}

glm::dvec2 AABB2::getCenter() const
{
    return (minPoint + maxPoint) * 0.5;
}

CADacomb::AABB3 AABB2::toAABB3(double zPadding) const
{
    return CADacomb::AABB3(glm::dvec3(minPoint.x, minPoint.y, -zPadding), glm::dvec3(maxPoint.x, maxPoint.y, zPadding));
}

bool AABB2::contains(const glm::dvec2& point) const
{
    return point.x >= minPoint.x && point.x <= maxPoint.x && point.y >= minPoint.y && point.y <= maxPoint.y;
}

bool AABB2::contains(const AABB2& other) const
{
    return other.minPoint.x >= minPoint.x && other.maxPoint.x <= maxPoint.x && other.minPoint.y >= minPoint.y && other.maxPoint.y <= maxPoint.y;
}

bool AABB2::intersects(const AABB2& other) const
{
    return minPoint.x <= other.maxPoint.x && maxPoint.x >= other.minPoint.x && minPoint.y <= other.maxPoint.y && maxPoint.y >= other.minPoint.y;
}

void AABB2::expand(const glm::dvec2& point)
{
    minPoint = glm::min(minPoint, point);
    maxPoint = glm::max(maxPoint, point);
}

void AABB2::expand(const AABB2& other)
{
    minPoint = glm::min(minPoint, other.minPoint);
    maxPoint = glm::max(maxPoint, other.maxPoint);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AABB2/ConstructionGettersAndToAABB3")
{
    AABB2 rect(glm::dvec2(1.0, 2.0), glm::dvec2(5.0, 8.0));
    CHECK(rect.getMin() == glm::dvec2(1.0, 2.0));
    CHECK(rect.getMax() == glm::dvec2(5.0, 8.0));
    CHECK(rect.getSize() == glm::dvec2(4.0, 6.0));
    CHECK(rect.getCenter() == glm::dvec2(3.0, 5.0));

    CADacomb::AABB3 box = rect.toAABB3(0.25);
    CHECK(box.getMin().x == Catch::Approx(1.0));
    CHECK(box.getMin().y == Catch::Approx(2.0));
    CHECK(box.getMin().z == Catch::Approx(-0.25));
    CHECK(box.getMax().x == Catch::Approx(5.0));
    CHECK(box.getMax().y == Catch::Approx(8.0));
    CHECK(box.getMax().z == Catch::Approx(0.25));
}

TEST_CASE("AABB2/ContainsIntersectsAndExpand")
{
    AABB2 rect(glm::dvec2(0.0, 0.0), glm::dvec2(10.0, 10.0));
    CHECK(rect.contains(glm::dvec2(5.0, 5.0)));
    CHECK_FALSE(rect.contains(glm::dvec2(-0.1, 5.0)));

    AABB2 inside(glm::dvec2(2.0, 2.0), glm::dvec2(8.0, 8.0));
    AABB2 overlap(glm::dvec2(8.0, 8.0), glm::dvec2(12.0, 12.0));
    AABB2 separate(glm::dvec2(20.0, 20.0), glm::dvec2(30.0, 30.0));

    CHECK(rect.contains(inside));
    CHECK_FALSE(rect.contains(overlap));
    CHECK(rect.intersects(overlap));
    CHECK_FALSE(rect.intersects(separate));

    rect.expand(glm::dvec2(-2.0, 14.0));
    CHECK(rect.getMin() == glm::dvec2(-2.0, 0.0));
    CHECK(rect.getMax() == glm::dvec2(10.0, 14.0));

    rect.expand(separate);
    CHECK(rect.getMax() == glm::dvec2(30.0, 30.0));
}
#endif
