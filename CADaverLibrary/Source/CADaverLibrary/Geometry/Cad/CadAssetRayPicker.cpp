#include "Geometry/Cad/CadAssetRayPicker.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/RaySegmentDistanceCalculator.h"
#include "CADacomb/Geometry/CAD/ShapeIndex.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Cad/CadEdgeSubObjectSelection.h"
#include "Geometry/Cad/CadFaceSubObjectSelection.h"
#include "Geometry/Cad/CadVertexSubObjectSelection.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Workspace/Selection/Picking/SelectionFrustum.h"
#include "Workspace/Selection/Picking/SelectionVisibilityBuffer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_set>

CadAssetRayPicker::CadAssetRayPicker() {}

CadAssetRayPicker::~CadAssetRayPicker() {}

void CadAssetRayPicker::setPickPixelScale(double worldUnitsPerPixelAtOrigin, double worldUnitsPerPixelPerDistance)
{
    pickPixelSizeAtOrigin = worldUnitsPerPixelAtOrigin;
    pickPixelSizeSlope    = worldUnitsPerPixelPerDistance;
}

double CadAssetRayPicker::computeTolerance(double rayT, double pixelRadius) const
{
    if (pickPixelSizeAtOrigin > 0.0 || pickPixelSizeSlope > 0.0)
    {
        return pixelRadius * (pickPixelSizeAtOrigin + pickPixelSizeSlope * rayT);
    }

    return std::max(rayT * 0.025, 0.15) * (pixelRadius / 7.0);
}

bool CadAssetRayPicker::isOccludedBySurface(const CADacomb::Ray& ray, const glm::dvec3& targetPoint, const CadAsset& cadAsset, double occlusionEps) const
{
    glm::dvec3 toTarget     = targetPoint - ray.getOrigin();
    double     distToTarget = glm::length(toTarget);
    if (distToTarget <= occlusionEps)
    {
        return false;
    }

    CADacomb::Ray visRay(ray.getOrigin(), toTarget);
    PickResult    visHit = triangulationPicker.pick(visRay, cadAsset.getTriangulation(), cadAsset.getId(), cadAsset.getType());
    return visHit.isHit() && visHit.getDistance() < distToTarget - occlusionEps;
}

CADacomb::AABB3 CadAssetRayPicker::getAABB(const Asset& asset) const
{
    const auto& cadAsset = static_cast<const CadAsset&>(asset);
    if (!cadAsset.getTriangulation().vertices.empty())
    {
        return triangulationPicker.getAABB(cadAsset.getTriangulation());
    }

    return cadAsset.getCadShape().getAABB();
}

PickResult CadAssetRayPicker::pick(const CADacomb::Ray& ray, const Asset& asset) const
{
    const auto& cadAsset   = static_cast<const CadAsset&>(asset);
    PickResult  faceResult = triangulationPicker.pick(ray, cadAsset.getTriangulation(), cadAsset.getId(), cadAsset.getType());

    double dirLenSq = glm::dot(ray.getDirection(), ray.getDirection());
    if (dirLenSq >= 1e-12)
    {
        CADacomb::AABB3 aabb         = getAABB(cadAsset);
        double          occlusionEps = std::max(glm::length(aabb.getMax() - aabb.getMin()) * 1e-4, 1e-5);

        CADacomb::CAD::ShapeIndex shapeIndex;
        shapeIndex.build(cadAsset.getCadShape());

        bool       foundVertex  = false;
        double     bestVertDist = std::numeric_limits<double>::max();
        double     bestVertRayT = std::numeric_limits<double>::max();
        long       bestVertId   = std::numeric_limits<long>::max();
        glm::dvec3 bestVertPos  = glm::dvec3(0.0);

        for (size_t i = 0; i < shapeIndex.getVertexCount(); i++)
        {
            const glm::dvec3& pos  = shapeIndex.getVertexPosition(i);
            double            rayT = glm::dot(pos - ray.getOrigin(), ray.getDirection()) / dirLenSq;
            if (rayT <= 0.0)
            {
                continue;
            }

            double tolerance = computeTolerance(rayT, 7.0);
            double dist      = glm::length(pos - (ray.getOrigin() + rayT * ray.getDirection()));
            long   id        = shapeIndex.getVertexId(i);
            if (dist <= tolerance)
            {
                if (isOccludedBySurface(ray, pos, cadAsset, occlusionEps))
                {
                    continue;
                }

                bool betterDist = dist < bestVertDist - 1e-6;
                bool sameDist   = std::abs(dist - bestVertDist) <= 1e-6;
                bool betterRayT = sameDist && (rayT < bestVertRayT - 1e-6);
                bool sameRayT   = sameDist && (std::abs(rayT - bestVertRayT) <= 1e-6);
                if (!foundVertex || betterDist || betterRayT || (sameRayT && id < bestVertId))
                {
                    foundVertex  = true;
                    bestVertDist = dist;
                    bestVertRayT = rayT;
                    bestVertId   = id;
                    bestVertPos  = pos;
                }
            }
        }

        if (foundVertex)
        {
            PickResult vertexResult;
            vertexResult.setHit(cadAsset.getId(), cadAsset.getType(), bestVertRayT, bestVertPos);
            auto vertexSub = std::make_shared<CadVertexSubObjectSelection>();
            vertexSub->add(bestVertId);
            vertexResult.setSubObject(vertexSub);
            return vertexResult;
        }

        bool       foundEdge    = false;
        double     bestEdgeDist = std::numeric_limits<double>::max();
        double     bestEdgeRayT = std::numeric_limits<double>::max();
        long       bestEdgeId   = std::numeric_limits<long>::max();
        glm::dvec3 bestEdgePt   = glm::dvec3(0.0);

        for (size_t i = 0; i < shapeIndex.getEdgeCount(); i++)
        {
            const std::vector<glm::dvec3>& polyline = shapeIndex.getEdgePolyline(i);
            long                           id       = shapeIndex.getEdgeId(i);
            for (size_t s = 0; s + 1 < polyline.size(); s++)
            {
                double     rayT      = 0.0;
                glm::dvec3 closestPt = glm::dvec3(0.0);
                double     dist      = CADacomb::RaySegmentDistanceCalculator::raySegmentDistance(ray, polyline[s], polyline[s + 1], rayT, closestPt);
                if (rayT <= 0.0)
                {
                    continue;
                }

                double tolerance = computeTolerance(rayT, 5.0);
                if (dist <= tolerance)
                {
                    if (isOccludedBySurface(ray, closestPt, cadAsset, occlusionEps))
                    {
                        continue;
                    }

                    bool betterDist = dist < bestEdgeDist - 1e-6;
                    bool sameDist   = std::abs(dist - bestEdgeDist) <= 1e-6;
                    bool betterRayT = sameDist && (rayT < bestEdgeRayT - 1e-6);
                    bool sameRayT   = sameDist && (std::abs(rayT - bestEdgeRayT) <= 1e-6);
                    if (!foundEdge || betterDist || betterRayT || (sameRayT && id < bestEdgeId))
                    {
                        foundEdge    = true;
                        bestEdgeDist = dist;
                        bestEdgeRayT = rayT;
                        bestEdgeId   = id;
                        bestEdgePt   = closestPt;
                    }
                }
            }
        }

        if (foundEdge)
        {
            PickResult edgeResult;
            edgeResult.setHit(cadAsset.getId(), cadAsset.getType(), bestEdgeRayT, bestEdgePt);
            auto edgeSub = std::make_shared<CadEdgeSubObjectSelection>();
            edgeSub->add(bestEdgeId);
            edgeResult.setSubObject(edgeSub);
            return edgeResult;
        }
    }

    if (!faceResult.isHit() || !faceResult.hasSubObject())
    {
        return faceResult;
    }

    const auto& faceIds = cadAsset.getTriangleFaceIds();
    auto        triSub  = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(faceResult.getSubObject());
    if (triSub && !faceIds.empty())
    {
        auto cadFaceSub = std::make_shared<CadFaceSubObjectSelection>();
        for (size_t triIdx : triSub->getIndices())
        {
            if (triIdx < faceIds.size())
            {
                cadFaceSub->add(faceIds[triIdx]);
            }
        }
        faceResult.setSubObject(cadFaceSub);
    }

    return faceResult;
}

bool CadAssetRayPicker::supportsSubObjectFrustumPicking() const
{
    return true;
}

std::shared_ptr<SubObjectSelection> CadAssetRayPicker::pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const
{
    const auto& cadAsset      = static_cast<const CadAsset&>(asset);
    const auto& triangulation = cadAsset.getTriangulation();
    const auto& faceIds       = cadAsset.getTriangleFaceIds();

    auto selection = std::make_shared<CadFaceSubObjectSelection>();
    if (triangulation.indices.size() < 3 || triangulation.vertices.empty() || faceIds.empty())
    {
        return selection;
    }

    FrustumContainment aabbClass = localFrustum.classifyAABB(triangulationPicker.getAABB(triangulation));
    if (aabbClass == FrustumContainment::Outside)
    {
        return selection;
    }

    const size_t triCount    = std::min(triangulation.indices.size() / 3, faceIds.size());
    const size_t vertexCount = triangulation.vertices.size();

    if (aabbClass == FrustumContainment::Inside)
    {
        for (size_t triIdx = 0; triIdx < triCount; triIdx++)
        {
            selection->add(faceIds[triIdx]);
        }
        return selection;
    }

    if (containment == RectSelectionContainment::Touch)
    {
        for (size_t triIdx = 0; triIdx < triCount; triIdx++)
        {
            size_t base = triIdx * 3;
            size_t i0   = triangulation.indices[base];
            size_t i1   = triangulation.indices[base + 1];
            size_t i2   = triangulation.indices[base + 2];
            if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
            {
                continue;
            }

            if (localFrustum.intersectsTriangle(triangulation.vertices[i0], triangulation.vertices[i1], triangulation.vertices[i2]))
            {
                selection->add(faceIds[triIdx]);
            }
        }
        return selection;
    }

    std::unordered_set<long> candidateFaces;
    std::unordered_set<long> excludedFaces;

    for (size_t triIdx = 0; triIdx < triCount; triIdx++)
    {
        long faceId = faceIds[triIdx];
        if (excludedFaces.find(faceId) != excludedFaces.end())
        {
            continue;
        }

        size_t base = triIdx * 3;
        size_t i0   = triangulation.indices[base];
        size_t i1   = triangulation.indices[base + 1];
        size_t i2   = triangulation.indices[base + 2];
        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
        {
            continue;
        }

        if (localFrustum.containsTriangle(triangulation.vertices[i0], triangulation.vertices[i1], triangulation.vertices[i2]))
        {
            candidateFaces.insert(faceId);
        }
        else
        {
            excludedFaces.insert(faceId);
        }
    }

    for (long faceId : candidateFaces)
    {
        if (excludedFaces.find(faceId) == excludedFaces.end())
        {
            selection->add(faceId);
        }
    }

    return selection;
}

void CadAssetRayPicker::rasterizeForVisibility(const SelectionFrustum& localFrustum, const Asset& asset, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const
{
    const auto& cadAsset      = static_cast<const CadAsset&>(asset);
    const auto& triangulation = cadAsset.getTriangulation();
    const auto& faceIds       = cadAsset.getTriangleFaceIds();

    const size_t triCount    = std::min(triangulation.indices.size() / 3, faceIds.size());
    const size_t vertexCount = triangulation.vertices.size();

    for (size_t triIdx = 0; triIdx < triCount; triIdx++)
    {
        size_t base = triIdx * 3;
        size_t i0   = triangulation.indices[base];
        size_t i1   = triangulation.indices[base + 1];
        size_t i2   = triangulation.indices[base + 2];
        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
        {
            continue;
        }

        const glm::dvec3& v0 = triangulation.vertices[i0];
        const glm::dvec3& v1 = triangulation.vertices[i1];
        const glm::dvec3& v2 = triangulation.vertices[i2];

        if (localFrustum.intersectsTriangle(v0, v1, v2))
        {
            visibilityBuffer.rasterizeTriangle(localFrustum, v0, v1, v2, assetIndex, faceIds[triIdx]);
        }
    }
}

std::shared_ptr<SubObjectSelection> CadAssetRayPicker::buildVisibleSelection(const SelectionFrustum&  localFrustum,
                                                                             const Asset&             asset,
                                                                             RectSelectionContainment containment,
                                                                             const std::set<size_t>&  visibleSubObjects) const
{
    auto selection = std::make_shared<CadFaceSubObjectSelection>();
    if (visibleSubObjects.empty())
    {
        return selection;
    }

    if (containment == RectSelectionContainment::Touch)
    {
        for (size_t faceId : visibleSubObjects)
        {
            selection->add(static_cast<long>(faceId));
        }
        return selection;
    }

    const auto&              cadAsset      = static_cast<const CadAsset&>(asset);
    const auto&              triangulation = cadAsset.getTriangulation();
    const auto&              faceIds       = cadAsset.getTriangleFaceIds();
    const size_t             triCount      = std::min(triangulation.indices.size() / 3, faceIds.size());
    const size_t             vertexCount   = triangulation.vertices.size();
    std::unordered_set<long> excludedFaces;

    for (size_t triIdx = 0; triIdx < triCount; triIdx++)
    {
        long faceId = faceIds[triIdx];
        if (faceId < 0 || visibleSubObjects.find(static_cast<size_t>(faceId)) == visibleSubObjects.end() || excludedFaces.find(faceId) != excludedFaces.end())
        {
            continue;
        }

        size_t base = triIdx * 3;
        size_t i0   = triangulation.indices[base];
        size_t i1   = triangulation.indices[base + 1];
        size_t i2   = triangulation.indices[base + 2];
        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
        {
            continue;
        }

        if (!localFrustum.containsTriangle(triangulation.vertices[i0], triangulation.vertices[i1], triangulation.vertices[i2]))
        {
            excludedFaces.insert(faceId);
        }
    }

    for (size_t faceId : visibleSubObjects)
    {
        long id = static_cast<long>(faceId);
        if (excludedFaces.find(id) == excludedFaces.end())
        {
            selection->add(id);
        }
    }

    return selection;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("CadAssetRayPicker/PicksSingleFaceAndFrustumModesOnBox")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(2.0, 2.0, 2.0));

    CadAsset asset;
    asset.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));
    REQUIRE_FALSE(asset.getTriangleFaceIds().empty());
    CHECK(asset.getTriangleFaceIds().size() == asset.getTriangulation().indices.size() / 3);

    CadAssetRayPicker picker;

    // Single ray hit on front face (z = +1)
    PickResult hitFront = picker.pick(CADacomb::Ray(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, -1.0)), asset);
    REQUIRE(hitFront.isHit());
    REQUIRE(hitFront.hasSubObject());
    auto frontSub = std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(hitFront.getSubObject());
    REQUIRE(frontSub != nullptr);
    CHECK(frontSub->getIds().size() == 1);

    // Frustum around whole box with XRay should select all 6 faces
    glm::dmat4       view = glm::lookAt(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4       proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, -20.0, 20.0);
    SelectionFrustum frustum(proj * view, glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0));

    auto allFaces = std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(picker.pickFrustum(frustum, asset, RectSelectionContainment::Include));
    REQUIRE(allFaces != nullptr);
    CHECK(allFaces->getIds().size() == 6);

    // VisibleSurface from +Z should only see the 1 front face
    SelectionVisibilityBuffer visBuf(64);
    picker.rasterizeForVisibility(frustum, asset, 0, visBuf);
    auto visFaces = std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(picker.buildVisibleSelection(frustum, asset, RectSelectionContainment::Include, visBuf.collectVisibleSubObjects(0)));
    REQUIRE(visFaces != nullptr);
    CHECK(visFaces->getIds().size() == 1);
    CHECK(visFaces->getIds() == frontSub->getIds());
}

TEST_CASE("CadAssetRayPicker/VertexBeatsEdgeAndFace")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(2.0, 2.0, 2.0));

    CadAsset asset;
    asset.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CadAssetRayPicker picker;
    PickResult        hit = picker.pick(CADacomb::Ray(glm::dvec3(1.0, 1.0, 5.0), glm::dvec3(0.0, 0.0, -1.0)), asset);
    REQUIRE(hit.isHit());
    REQUIRE(hit.hasSubObject());
    auto vertexSub = std::dynamic_pointer_cast<const CadVertexSubObjectSelection>(hit.getSubObject());
    REQUIRE(vertexSub != nullptr);
    CHECK(vertexSub->getIds().size() == 1);
}

TEST_CASE("CadAssetRayPicker/EdgeBeatsFace")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(2.0, 2.0, 2.0));

    CadAsset asset;
    asset.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CadAssetRayPicker picker;
    PickResult        hit = picker.pick(CADacomb::Ray(glm::dvec3(1.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, -1.0)), asset);
    REQUIRE(hit.isHit());
    REQUIRE(hit.hasSubObject());
    auto edgeSub = std::dynamic_pointer_cast<const CadEdgeSubObjectSelection>(hit.getSubObject());
    REQUIRE(edgeSub != nullptr);
    CHECK(edgeSub->getIds().size() == 1);
}

TEST_CASE("CadAssetRayPicker/MissReturnsNoHit")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(2.0, 2.0, 2.0));

    CadAsset asset;
    asset.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CadAssetRayPicker picker;
    PickResult        miss = picker.pick(CADacomb::Ray(glm::dvec3(10.0, 10.0, 5.0), glm::dvec3(0.0, 0.0, -1.0)), asset);
    CHECK_FALSE(miss.isHit());
}

TEST_CASE("CadAssetRayPicker/OrthoPixelScaleIgnoresLargeRayDistance")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(2.0, 2.0, 2.0));

    CadAsset asset;
    asset.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CadAssetRayPicker picker;
    picker.setPickPixelScale(0.002, 0.0);

    PickResult faceHit = picker.pick(CADacomb::Ray(glm::dvec3(0.85, 0.0, 10000.0), glm::dvec3(0.0, 0.0, -1.0)), asset);
    REQUIRE(faceHit.isHit());
    CHECK(std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(faceHit.getSubObject()) != nullptr);

    PickResult edgeHit = picker.pick(CADacomb::Ray(glm::dvec3(1.0, 0.0, 10000.0), glm::dvec3(0.0, 0.0, -1.0)), asset);
    REQUIRE(edgeHit.isHit());
    CHECK(std::dynamic_pointer_cast<const CadEdgeSubObjectSelection>(edgeHit.getSubObject()) != nullptr);
}

TEST_CASE("CadAssetRayPicker/OccludedBackEdgeNotPickedThroughFrontFace")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(-1.0, -1.0, -0.05), glm::dvec3(2.0, 2.0, 0.1));

    CadAsset asset;
    asset.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CadAssetRayPicker picker;
    picker.setPickPixelScale(0.002, 0.0);

    glm::dvec3 origin(0.0, 0.0, 5.0);
    glm::dvec3 backEdge(1.0, 0.0, -0.05);
    PickResult hit = picker.pick(CADacomb::Ray(origin, backEdge - origin), asset);
    REQUIRE(hit.isHit());
    CHECK(std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(hit.getSubObject()) != nullptr);
}
#endif
