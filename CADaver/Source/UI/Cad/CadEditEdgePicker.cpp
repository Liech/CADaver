#include "UI/Cad/CadEditEdgePicker.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/RaySegmentDistanceCalculator.h"
#include "CADacomb/Geometry/CAD/ShapeIndex.h"
#include "Geometry/Cad/CadAsset.h"
#include "Workspace/Selection/Picking/PickResult.h"

#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

CadEditEdgePicker::CadEditEdgePicker() {}

CadEditEdgePicker::~CadEditEdgePicker() {}

bool CadEditEdgePicker::pickEdgePoint(const glm::vec2&                   mousePos,
                                      const CadAsset&                    cadAsset,
                                      const CADacomb::CAD::ShapeIndex&   shapeIndex,
                                      const Vulcant::Toolkit::SceneData& sceneData,
                                      long&                              outEdgeId,
                                      double&                            outNormalizedParam,
                                      glm::dvec3&                        outWorldPoint) const
{
    if (sceneData.resolution.x <= 0.0f || sceneData.resolution.y <= 0.0f)
    {
        return false;
    }

    CADacomb::Ray worldRay = CADacomb::Ray::fromScreen(mousePos, sceneData.resolution, sceneData.invViewMatrix, sceneData.invProjectionMatrix);

    double     ndcX        = (2.0 * static_cast<double>(mousePos.x)) / static_cast<double>(sceneData.resolution.x) - 1.0;
    double     ndcY        = (2.0 * static_cast<double>(mousePos.y)) / static_cast<double>(sceneData.resolution.y) - 1.0;
    double     ndcXNext    = (2.0 * static_cast<double>(mousePos.x + 1.0f)) / static_cast<double>(sceneData.resolution.x) - 1.0;
    glm::dmat4 invViewProj = glm::dmat4(sceneData.invViewMatrix) * glm::dmat4(sceneData.invProjectionMatrix);

    glm::dvec4 near0H = invViewProj * glm::dvec4(ndcX, ndcY, -1.0, 1.0);
    glm::dvec4 mid0H  = invViewProj * glm::dvec4(ndcX, ndcY, 0.0, 1.0);
    glm::dvec4 near1H = invViewProj * glm::dvec4(ndcXNext, ndcY, -1.0, 1.0);
    glm::dvec4 mid1H  = invViewProj * glm::dvec4(ndcXNext, ndcY, 0.0, 1.0);

    double pixelAtOrigin = 0.0;
    double pixelSlope    = 0.0;
    if (glm::abs(near0H.w) >= 1e-12 && glm::abs(mid0H.w) >= 1e-12 && glm::abs(near1H.w) >= 1e-12 && glm::abs(mid1H.w) >= 1e-12)
    {
        glm::dvec3 near0 = glm::dvec3(near0H) / near0H.w;
        glm::dvec3 mid0  = glm::dvec3(mid0H) / mid0H.w;
        glm::dvec3 near1 = glm::dvec3(near1H) / near1H.w;
        glm::dvec3 mid1  = glm::dvec3(mid1H) / mid1H.w;
        pixelAtOrigin    = glm::length(near1 - near0);
        double midDist   = glm::length(mid0 - near0);
        double atMid     = glm::length(mid1 - mid0);
        pixelSlope       = (midDist > 1e-12) ? std::max((atMid - pixelAtOrigin) / midDist, 0.0) : 0.0;
    }

    glm::dmat4    model         = cadAsset.getWorldTransform();
    glm::dmat4    inverseModel  = glm::inverse(model);
    glm::dvec3    localOrigin   = glm::dvec3(inverseModel * glm::dvec4(worldRay.getOrigin(), 1.0));
    glm::dvec3    localDir      = glm::dvec3(inverseModel * glm::dvec4(worldRay.getDirection(), 0.0));
    double        localDirScale = glm::length(localDir);
    CADacomb::Ray localRay(localOrigin, localDir);
    double        localPixelAtOrigin = pixelAtOrigin * localDirScale;

    CADacomb::AABB3 aabb         = cadAsset.getCadShape().getAABB();
    double          occlusionEps = std::max(glm::length(aabb.getMax() - aabb.getMin()) * 1e-4, 1e-5);

    bool       found      = false;
    double     bestDist   = std::numeric_limits<double>::max();
    double     bestRayT   = std::numeric_limits<double>::max();
    long       bestEdgeId = 0;
    double     bestParam  = 0.5;
    glm::dvec3 bestLocalPt(0.0);

    for (size_t i = 0; i < shapeIndex.getEdgeCount(); i++)
    {
        const std::vector<glm::dvec3>& polyline = shapeIndex.getEdgePolyline(i);
        if (polyline.size() < 2)
        {
            continue;
        }

        long   edgeId   = shapeIndex.getEdgeId(i);
        size_t segCount = polyline.size() - 1;
        for (size_t s = 0; s < segCount; s++)
        {
            double     rayT      = 0.0;
            glm::dvec3 closestPt = glm::dvec3(0.0);
            double     dist      = CADacomb::RaySegmentDistanceCalculator::raySegmentDistance(localRay, polyline[s], polyline[s + 1], rayT, closestPt);
            if (rayT <= 0.0)
            {
                continue;
            }

            double tolerance = (localPixelAtOrigin > 0.0 || pixelSlope > 0.0) ? (8.0 * (localPixelAtOrigin + pixelSlope * rayT)) : 0.15;
            if (dist > tolerance)
            {
                continue;
            }

            glm::dvec3 toTarget     = closestPt - localRay.getOrigin();
            double     distToTarget = glm::length(toTarget);
            if (distToTarget > occlusionEps)
            {
                CADacomb::Ray visRay(localRay.getOrigin(), toTarget);
                PickResult    visHit = triangulationPicker.pick(visRay, cadAsset.getTriangulation(), cadAsset.getId(), cadAsset.getType());
                if (visHit.isHit() && visHit.getDistance() < distToTarget - occlusionEps)
                {
                    continue;
                }
            }

            bool betterDist = dist < bestDist - 1e-6;
            bool sameDist   = std::abs(dist - bestDist) <= 1e-6;
            bool betterRayT = sameDist && (rayT < bestRayT - 1e-6);
            if (!found || betterDist || betterRayT)
            {
                glm::dvec3 segVec   = polyline[s + 1] - polyline[s];
                double     segLenSq = glm::dot(segVec, segVec);
                double     segFrac  = (segLenSq > 1e-12) ? std::clamp(glm::dot(closestPt - polyline[s], segVec) / segLenSq, 0.0, 1.0) : 0.0;

                found       = true;
                bestDist    = dist;
                bestRayT    = rayT;
                bestEdgeId  = edgeId;
                bestParam   = std::clamp((static_cast<double>(s) + segFrac) / static_cast<double>(segCount), 0.02, 0.98);
                bestLocalPt = closestPt;
            }
        }
    }

    if (!found)
    {
        return false;
    }

    outEdgeId          = bestEdgeId;
    outNormalizedParam = bestParam;
    outWorldPoint      = glm::dvec3(model * glm::dvec4(bestLocalPt, 1.0));
    return true;
}
