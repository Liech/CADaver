#include "Geometry/Curve/CurveAssetRayPicker.h"

#include "Geometry/Curve/CurveAsset.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Workspace/Selection/Picking/PickResult.h"

#include <algorithm>
#include <cmath>
#include <limits>

CurveAssetRayPicker::CurveAssetRayPicker() {}

CurveAssetRayPicker::~CurveAssetRayPicker() {}

CADacomb::AABB3 CurveAssetRayPicker::getAABB(const Asset& asset) const
{
    const auto* curveAsset = dynamic_cast<const CurveAsset*>(&asset);
    if (!curveAsset)
    {
        return CADacomb::AABB3();
    }

    const auto& pts = curveAsset->getSampledPoints();
    if (pts.empty())
    {
        return CADacomb::AABB3();
    }

    glm::dvec3 minPt = pts[0];
    glm::dvec3 maxPt = pts[0];
    for (size_t i = 1; i < pts.size(); i++)
    {
        minPt = glm::min(minPt, pts[i]);
        maxPt = glm::max(maxPt, pts[i]);
    }

    double diag = glm::length(maxPt - minPt);
    double pad  = std::max(diag * 0.03, 0.25);
    return CADacomb::AABB3(minPt - glm::dvec3(pad), maxPt + glm::dvec3(pad));
}

PickResult CurveAssetRayPicker::pick(const CADacomb::Ray& localRay, const Asset& asset) const
{
    PickResult  result;
    const auto* curveAsset = dynamic_cast<const CurveAsset*>(&asset);
    if (!curveAsset)
    {
        return result;
    }

    const auto& pts = curveAsset->getSampledPoints();
    if (pts.size() < 2)
    {
        return result;
    }

    double     bestDist  = std::numeric_limits<double>::max();
    double     bestRayT  = std::numeric_limits<double>::max();
    glm::dvec3 bestHitPt = glm::dvec3(0.0);
    bool       foundHit  = false;

    for (size_t i = 0; i + 1 < pts.size(); i++)
    {
        double     rayT      = 0.0;
        glm::dvec3 closestPt = glm::dvec3(0.0);
        double     dist      = raySegmentDistance(localRay, pts[i], pts[i + 1], rayT, closestPt);
        double     tolerance = std::max(rayT * 0.025, 0.15);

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
        result.setHit(curveAsset->getId(), curveAsset->getType(), bestRayT, bestHitPt);
    }

    return result;
}

double CurveAssetRayPicker::raySegmentDistance(const CADacomb::Ray& ray, const glm::dvec3& segA, const glm::dvec3& segB, double& outRayT, glm::dvec3& outClosestSegPoint)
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
