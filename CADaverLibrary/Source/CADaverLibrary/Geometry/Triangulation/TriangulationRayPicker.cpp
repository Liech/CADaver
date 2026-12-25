#include "Geometry/Triangulation/TriangulationRayPicker.h"

#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Workspace/Selection/Picking/SelectionFrustum.h"
#include "Workspace/Selection/Picking/SelectionVisibilityBuffer.h"

#include <limits>
#include <memory>

TriangulationRayPicker::TriangulationRayPicker() {}

TriangulationRayPicker::~TriangulationRayPicker() {}

CADacomb::AABB3 TriangulationRayPicker::getAABB(const CADacomb::Triangulation& triangulation) const
{
    if (triangulation.vertices.empty())
    {
        return CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(-1.0));
    }
    auto aabb = triangulation.getAABB();
    return CADacomb::AABB3(aabb.first, aabb.first + aabb.second);
}

PickResult TriangulationRayPicker::pick(const CADacomb::Ray& ray, const CADacomb::Triangulation& triangulation, const CADacomb::GUID& assetGuid, const std::string& assetType) const
{
    PickResult result;
    bool       anyHit          = false;
    double     closestDistance = std::numeric_limits<double>::max();
    size_t     closestTriIndex = 0;

    const size_t indexCount  = triangulation.indices.size();
    const size_t vertexCount = triangulation.vertices.size();

    for (size_t i = 0; i + 2 < indexCount; i += 3)
    {
        size_t i0 = triangulation.indices[i];
        size_t i1 = triangulation.indices[i + 1];
        size_t i2 = triangulation.indices[i + 2];

        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
        {
            continue;
        }

        double hitDist = 0.0;
        if (intersectTriangle(ray, triangulation.vertices[i0], triangulation.vertices[i1], triangulation.vertices[i2], hitDist))
        {
            if (hitDist < closestDistance)
            {
                closestDistance = hitDist;
                closestTriIndex = i / 3;
                anyHit          = true;
            }
        }
    }

    if (anyHit)
    {
        result.setHit(assetGuid, assetType, closestDistance, ray.getOrigin() + ray.getDirection() * closestDistance);
        auto triSelection = std::make_shared<TriangleSubObjectSelection>();
        triSelection->add(closestTriIndex);
        result.setSubObject(triSelection);
    }

    return result;
}

std::shared_ptr<SubObjectSelection> TriangulationRayPicker::pickFrustum(const SelectionFrustum& localFrustum, const CADacomb::Triangulation& triangulation, RectSelectionContainment containment) const
{
    auto selection = std::make_shared<TriangleSubObjectSelection>();

    const size_t indexCount  = triangulation.indices.size();
    const size_t vertexCount = triangulation.vertices.size();
    if (indexCount < 3 || vertexCount == 0)
    {
        return selection;
    }

    FrustumContainment aabbClass = localFrustum.classifyAABB(getAABB(triangulation));
    if (aabbClass == FrustumContainment::Outside)
    {
        return selection;
    }

    if (aabbClass == FrustumContainment::Inside)
    {
        size_t triCount = indexCount / 3;
        for (size_t triIdx = 0; triIdx < triCount; triIdx++)
        {
            selection->add(triIdx);
        }
        return selection;
    }

    for (size_t i = 0; i + 2 < indexCount; i += 3)
    {
        size_t i0 = triangulation.indices[i];
        size_t i1 = triangulation.indices[i + 1];
        size_t i2 = triangulation.indices[i + 2];

        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
        {
            continue;
        }

        const glm::dvec3& v0 = triangulation.vertices[i0];
        const glm::dvec3& v1 = triangulation.vertices[i1];
        const glm::dvec3& v2 = triangulation.vertices[i2];

        bool match = (containment == RectSelectionContainment::Include) ? localFrustum.containsTriangle(v0, v1, v2) : localFrustum.intersectsTriangle(v0, v1, v2);
        if (match)
        {
            selection->add(i / 3);
        }
    }

    return selection;
}

void TriangulationRayPicker::rasterizeForVisibility(const SelectionFrustum&        localFrustum,
                                                    const CADacomb::Triangulation& triangulation,
                                                    uint32_t                       assetIndex,
                                                    SelectionVisibilityBuffer&     visibilityBuffer) const
{
    const size_t indexCount  = triangulation.indices.size();
    const size_t vertexCount = triangulation.vertices.size();

    for (size_t i = 0; i + 2 < indexCount; i += 3)
    {
        size_t i0 = triangulation.indices[i];
        size_t i1 = triangulation.indices[i + 1];
        size_t i2 = triangulation.indices[i + 2];

        if (i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
        {
            continue;
        }

        const glm::dvec3& v0 = triangulation.vertices[i0];
        const glm::dvec3& v1 = triangulation.vertices[i1];
        const glm::dvec3& v2 = triangulation.vertices[i2];

        if (localFrustum.intersectsTriangle(v0, v1, v2))
        {
            visibilityBuffer.rasterizeTriangle(localFrustum, v0, v1, v2, assetIndex, i / 3);
        }
    }
}

std::shared_ptr<SubObjectSelection> TriangulationRayPicker::buildVisibleSelection(const SelectionFrustum&        localFrustum,
                                                                                  const CADacomb::Triangulation& triangulation,
                                                                                  RectSelectionContainment       containment,
                                                                                  const std::set<size_t>&        visibleSubObjects) const
{
    auto selection = std::make_shared<TriangleSubObjectSelection>();

    const size_t indexCount  = triangulation.indices.size();
    const size_t vertexCount = triangulation.vertices.size();

    for (size_t triIdx : visibleSubObjects)
    {
        size_t base = triIdx * 3;
        if (base + 2 >= indexCount)
        {
            continue;
        }

        if (containment == RectSelectionContainment::Touch)
        {
            selection->add(triIdx);
            continue;
        }

        size_t i0 = triangulation.indices[base];
        size_t i1 = triangulation.indices[base + 1];
        size_t i2 = triangulation.indices[base + 2];
        if (i0 < vertexCount && i1 < vertexCount && i2 < vertexCount && localFrustum.containsTriangle(triangulation.vertices[i0], triangulation.vertices[i1], triangulation.vertices[i2]))
        {
            selection->add(triIdx);
        }
    }

    return selection;
}

bool TriangulationRayPicker::intersectTriangle(const CADacomb::Ray& ray, const glm::dvec3& v0, const glm::dvec3& v1, const glm::dvec3& v2, double& outDistance) const
{
    const double     epsilon = 1e-9;
    const glm::dvec3 edge1   = v1 - v0;
    const glm::dvec3 edge2   = v2 - v0;
    const glm::dvec3 pVec    = glm::cross(ray.getDirection(), edge2);
    const double     det     = glm::dot(edge1, pVec);

    if (glm::abs(det) < epsilon)
    {
        return false;
    }

    const double     invDet = 1.0 / det;
    const glm::dvec3 tVec   = ray.getOrigin() - v0;
    const double     u      = glm::dot(tVec, pVec) * invDet;
    if (u < 0.0 || u > 1.0)
    {
        return false;
    }

    const glm::dvec3 qVec = glm::cross(tVec, edge1);
    const double     v    = glm::dot(ray.getDirection(), qVec) * invDet;
    if (v < 0.0 || u + v > 1.0)
    {
        return false;
    }

    const double t = glm::dot(edge2, qVec) * invDet;
    if (t <= epsilon)
    {
        return false;
    }

    outDistance = t;
    return true;
}
