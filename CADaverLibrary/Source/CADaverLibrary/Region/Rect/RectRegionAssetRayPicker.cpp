#include "Region/Rect/RectRegionAssetRayPicker.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Workspace/Selection/Picking/PickResult.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

RectRegionAssetRayPicker::RectRegionAssetRayPicker() {}

RectRegionAssetRayPicker::~RectRegionAssetRayPicker() {}

CADacomb::AABB3 RectRegionAssetRayPicker::getAABB(const Asset& asset) const
{
    const auto* rectAsset = dynamic_cast<const RectRegionAsset*>(&asset);
    if (!rectAsset)
    {
        return CADacomb::AABB3();
    }

    const AABB2& bounds = rectAsset->getBounds();
    double       diag   = glm::length(bounds.getMax() - bounds.getMin());
    double       pad    = std::max(diag * 0.03, 0.25);
    return CADacomb::AABB3(glm::dvec3(bounds.getMin().x - pad, bounds.getMin().y - pad, -pad), glm::dvec3(bounds.getMax().x + pad, bounds.getMax().y + pad, pad));
}

PickResult RectRegionAssetRayPicker::pick(const CADacomb::Ray& localRay, const Asset& asset) const
{
    PickResult  result;
    const auto* rectAsset = dynamic_cast<const RectRegionAsset*>(&asset);
    if (!rectAsset)
    {
        return result;
    }

    const glm::dvec2& mn = rectAsset->getBounds().getMin();
    const glm::dvec2& mx = rectAsset->getBounds().getMax();

    const std::array<glm::dvec3, 4> corners = { glm::dvec3(mn.x, mn.y, 0.0), glm::dvec3(mx.x, mn.y, 0.0), glm::dvec3(mx.x, mx.y, 0.0), glm::dvec3(mn.x, mx.y, 0.0) };

    const std::array<std::pair<size_t, size_t>, 4> edges = {
        { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } }
    };

    double     bestDist  = std::numeric_limits<double>::max();
    double     bestRayT  = std::numeric_limits<double>::max();
    glm::dvec3 bestHitPt = glm::dvec3(0.0);
    bool       foundHit  = false;

    for (const auto& edge : edges)
    {
        double     rayT      = 0.0;
        glm::dvec3 closestPt = glm::dvec3(0.0);
        double     dist      = raySegmentDistance(localRay, corners[edge.first], corners[edge.second], rayT, closestPt);
        double     tolerance = std::max(rayT * 0.025, 0.12);

        if (rayT > 0.0 && dist <= tolerance && (dist < bestDist || (std::abs(dist - bestDist) < 1e-6 && rayT < bestRayT)))
        {
            bestDist  = dist;
            bestRayT  = rayT;
            bestHitPt = closestPt;
            foundHit  = true;
        }
    }

    if (foundHit)
    {
        result.setHit(rectAsset->getId(), rectAsset->getType(), bestRayT, bestHitPt);
    }

    return result;
}

double RectRegionAssetRayPicker::raySegmentDistance(const CADacomb::Ray& ray, const glm::dvec3& segA, const glm::dvec3& segB, double& outRayT, glm::dvec3& outClosestSegPoint)
{
    glm::dvec3 u = ray.getDirection();
    glm::dvec3 v = segB - segA;
    glm::dvec3 w = ray.getOrigin() - segA;

    double a = glm::dot(u, u);
    double b = glm::dot(u, v);
    double c = glm::dot(v, v);
    double d = glm::dot(u, w);
    double e = glm::dot(v, w);
    double D = a * c - b * b;

    double sN = 0.0;
    double sD = D;
    double tN = 0.0;
    double tD = D;

    if (D < 1e-12)
    {
        sN = 0.0;
        sD = 1.0;
        tN = e;
        tD = c;
    }
    else
    {
        sN = (b * e - c * d);
        tN = (a * e - b * d);
        if (sN < 0.0)
        {
            sN = 0.0;
            tN = e;
            tD = c;
        }
    }

    if (tN < 0.0)
    {
        tN = 0.0;
        if (-d < 0.0)
        {
            sN = 0.0;
        }
        else
        {
            sN = -d;
            sD = a;
        }
    }
    else if (tN > tD)
    {
        tN = tD;
        if ((-d + b) < 0.0)
        {
            sN = 0.0;
        }
        else
        {
            sN = (-d + b);
            sD = a;
        }
    }

    double sc = (std::abs(sN) < 1e-12) ? 0.0 : (sN / sD);
    double tc = (std::abs(tN) < 1e-12) ? 0.0 : (tN / tD);
    if (sc < 0.0)
    {
        sc = 0.0;
    }
    tc = std::clamp(tc, 0.0, 1.0);

    outRayT            = sc;
    outClosestSegPoint = segA + tc * v;
    glm::dvec3 rayPt   = ray.getOrigin() + sc * u;
    return glm::length(rayPt - outClosestSegPoint);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("RectRegionAssetRayPicker/PicksEdgesButNotInterior")
{
    RectRegionAsset rect;
    rect.setBounds(AABB2(glm::dvec2(-2.0, -2.0), glm::dvec2(2.0, 2.0)));

    RectRegionAssetRayPicker picker;

    CADacomb::Ray centerRay(glm::dvec3(0.0, 0.0, 10.0), glm::dvec3(0.0, 0.0, -1.0));
    PickResult    centerHit = picker.pick(centerRay, rect);
    CHECK_FALSE(centerHit.isHit());

    CADacomb::Ray edgeRay(glm::dvec3(0.0, 2.0, 10.0), glm::dvec3(0.0, 0.0, -1.0));
    PickResult    edgeHit = picker.pick(edgeRay, rect);
    REQUIRE(edgeHit.isHit());
    CHECK(edgeHit.getAssetGuid() == rect.getId());
    CHECK(edgeHit.getAssetType() == "RectRegion");
}
#endif
