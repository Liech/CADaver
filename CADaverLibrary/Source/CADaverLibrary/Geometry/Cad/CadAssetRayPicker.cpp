#include "Geometry/Cad/CadAssetRayPicker.h"

#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Cad/CadFaceSubObjectSelection.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Workspace/Selection/Picking/SelectionFrustum.h"
#include "Workspace/Selection/Picking/SelectionVisibilityBuffer.h"

#include <unordered_set>

CadAssetRayPicker::CadAssetRayPicker() {}

CadAssetRayPicker::~CadAssetRayPicker() {}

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
    const auto& cadAsset = static_cast<const CadAsset&>(asset);
    PickResult  result   = triangulationPicker.pick(ray, cadAsset.getTriangulation(), cadAsset.getId(), cadAsset.getType());

    if (!result.isHit() || !result.hasSubObject())
    {
        return result;
    }

    const auto& faceIndices = cadAsset.getTriangleFaceIndices();
    auto        triSub      = std::dynamic_pointer_cast<const TriangleSubObjectSelection>(result.getSubObject());
    if (triSub && !faceIndices.empty())
    {
        auto cadFaceSub = std::make_shared<CadFaceSubObjectSelection>();
        for (size_t triIdx : triSub->getIndices())
        {
            if (triIdx < faceIndices.size())
            {
                cadFaceSub->add(faceIndices[triIdx]);
            }
        }
        result.setSubObject(cadFaceSub);
    }

    return result;
}

bool CadAssetRayPicker::supportsSubObjectFrustumPicking() const
{
    return true;
}

std::shared_ptr<SubObjectSelection> CadAssetRayPicker::pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const
{
    const auto& cadAsset      = static_cast<const CadAsset&>(asset);
    const auto& triangulation = cadAsset.getTriangulation();
    const auto& faceIndices   = cadAsset.getTriangleFaceIndices();

    auto selection = std::make_shared<CadFaceSubObjectSelection>();
    if (triangulation.indices.size() < 3 || triangulation.vertices.empty() || faceIndices.empty())
    {
        return selection;
    }

    FrustumContainment aabbClass = localFrustum.classifyAABB(triangulationPicker.getAABB(triangulation));
    if (aabbClass == FrustumContainment::Outside)
    {
        return selection;
    }

    const size_t triCount    = std::min(triangulation.indices.size() / 3, faceIndices.size());
    const size_t vertexCount = triangulation.vertices.size();

    if (aabbClass == FrustumContainment::Inside)
    {
        for (size_t triIdx = 0; triIdx < triCount; triIdx++)
        {
            selection->add(faceIndices[triIdx]);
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
                selection->add(faceIndices[triIdx]);
            }
        }
        return selection;
    }

    std::unordered_set<size_t> candidateFaces;
    std::unordered_set<size_t> excludedFaces;

    for (size_t triIdx = 0; triIdx < triCount; triIdx++)
    {
        size_t faceId = faceIndices[triIdx];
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

    for (size_t faceId : candidateFaces)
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
    const auto& faceIndices   = cadAsset.getTriangleFaceIndices();

    const size_t triCount    = std::min(triangulation.indices.size() / 3, faceIndices.size());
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
            visibilityBuffer.rasterizeTriangle(localFrustum, v0, v1, v2, assetIndex, faceIndices[triIdx]);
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
            selection->add(faceId);
        }
        return selection;
    }

    const auto&                cadAsset      = static_cast<const CadAsset&>(asset);
    const auto&                triangulation = cadAsset.getTriangulation();
    const auto&                faceIndices   = cadAsset.getTriangleFaceIndices();
    const size_t               triCount      = std::min(triangulation.indices.size() / 3, faceIndices.size());
    const size_t               vertexCount   = triangulation.vertices.size();
    std::unordered_set<size_t> excludedFaces;

    for (size_t triIdx = 0; triIdx < triCount; triIdx++)
    {
        size_t faceId = faceIndices[triIdx];
        if (visibleSubObjects.find(faceId) == visibleSubObjects.end() || excludedFaces.find(faceId) != excludedFaces.end())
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
        if (excludedFaces.find(faceId) == excludedFaces.end())
        {
            selection->add(faceId);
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
    REQUIRE_FALSE(asset.getTriangleFaceIndices().empty());
    CHECK(asset.getTriangleFaceIndices().size() == asset.getTriangulation().indices.size() / 3);

    CadAssetRayPicker picker;

    // Single ray hit on front face (z = +1)
    PickResult hitFront = picker.pick(CADacomb::Ray(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, -1.0)), asset);
    REQUIRE(hitFront.isHit());
    REQUIRE(hitFront.hasSubObject());
    auto frontSub = std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(hitFront.getSubObject());
    REQUIRE(frontSub != nullptr);
    CHECK(frontSub->getIndices().size() == 1);

    // Frustum around whole box with XRay should select all 6 faces
    glm::dmat4       view = glm::lookAt(glm::dvec3(0.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0));
    glm::dmat4       proj = glm::ortho(-2.0, 2.0, -2.0, 2.0, -20.0, 20.0);
    SelectionFrustum frustum(proj * view, glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0));

    auto allFaces = std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(picker.pickFrustum(frustum, asset, RectSelectionContainment::Include));
    REQUIRE(allFaces != nullptr);
    CHECK(allFaces->getIndices().size() == 6);

    // VisibleSurface from +Z should only see the 1 front face
    SelectionVisibilityBuffer visBuf(64);
    picker.rasterizeForVisibility(frustum, asset, 0, visBuf);
    auto visFaces = std::dynamic_pointer_cast<const CadFaceSubObjectSelection>(picker.buildVisibleSelection(frustum, asset, RectSelectionContainment::Include, visBuf.collectVisibleSubObjects(0)));
    REQUIRE(visFaces != nullptr);
    CHECK(visFaces->getIndices().size() == 1);
    CHECK(visFaces->getIndices() == frontSub->getIndices());
}
#endif
