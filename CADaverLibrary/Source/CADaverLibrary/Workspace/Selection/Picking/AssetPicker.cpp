#include "Workspace/Selection/Picking/AssetPicker.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Region/RegionContentResolver.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"
#include "Workspace/Selection/Picking/PickResult.h"
#include "Workspace/Selection/Picking/SelectionFrustum.h"
#include "Workspace/Selection/Picking/SelectionVisibilityBuffer.h"
#include "Workspace/Selection/SubObjectSelection.h"

#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <limits>

AssetPicker::AssetPicker() {}

AssetPicker::~AssetPicker() {}

PickResult AssetPicker::pickRay(const CADacomb::Ray& ray, const Project& project, double pixelSizeAtOrigin, double pixelSizeSlope) const
{
    PickResult                                              bestResult;
    double                                                  closestDistance = std::numeric_limits<double>::max();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph           = project.getSceneGraph().lock();
    std::vector<CADacomb::GUID>                             assetIds        = graph ? graph->getAssets(project.getRootAssetId(), true) : std::vector<CADacomb::GUID>();

    for (const CADacomb::GUID& assetId : assetIds)
    {
        std::shared_ptr<const Asset> asset = project.getAsset(assetId);
        if (!asset)
        {
            continue;
        }

        if (asset->getVisible())
        {
            auto typePicker = factory.create(asset->getType());
            if (typePicker)
            {
                typePicker->setProject(&project);

                glm::dmat4    model         = asset->getWorldTransform();
                glm::dmat4    inverseModel  = glm::inverse(model);
                glm::dvec3    localOrigin   = glm::dvec3(inverseModel * glm::dvec4(ray.getOrigin(), 1.0));
                glm::dvec3    localDir      = glm::dvec3(inverseModel * glm::dvec4(ray.getDirection(), 0.0));
                double        localDirScale = glm::length(localDir);
                CADacomb::Ray localRay(localOrigin, localDir);
                typePicker->setPickPixelScale(pixelSizeAtOrigin * localDirScale, pixelSizeSlope);

                CADacomb::AABB3 aabb     = typePicker->getAABB(*asset);
                double          aabbDist = 0.0;
                if (intersectAABB(localRay, aabb, aabbDist))
                {
                    glm::dvec3 worldEntry = glm::dvec3(model * glm::dvec4(localRay.getOrigin() + localRay.getDirection() * aabbDist, 1.0));
                    if (glm::length(worldEntry - ray.getOrigin()) < closestDistance)
                    {
                        PickResult candidate = typePicker->pick(localRay, *asset);
                        if (candidate.isHit())
                        {
                            glm::dvec3 worldHit      = glm::dvec3(model * glm::dvec4(candidate.getHitPoint(), 1.0));
                            double     worldDistance = glm::length(worldHit - ray.getOrigin());
                            if (worldDistance < closestDistance)
                            {
                                candidate.setHit(candidate.getAssetGuid(), candidate.getAssetType(), worldDistance, worldHit);
                                closestDistance = worldDistance;
                                bestResult      = candidate;
                            }
                        }
                    }
                }
            }
        }

        if (graph)
        {
            for (const CADacomb::GUID& contentId : RegionContentResolver::getLinkedContentIds(*graph, *asset))
            {
                std::shared_ptr<const Asset> content = project.getAsset(contentId);
                if (!content || !content->getVisible())
                {
                    continue;
                }

                auto contentPicker = factory.create(content->getType());
                if (!contentPicker)
                {
                    continue;
                }
                contentPicker->setProject(&project);
                contentPicker->setRegion(asset->getId());

                glm::dmat4    model         = asset->getWorldTransform();
                glm::dmat4    inverseModel  = glm::inverse(model);
                glm::dvec3    localOrigin   = glm::dvec3(inverseModel * glm::dvec4(ray.getOrigin(), 1.0));
                glm::dvec3    localDir      = glm::dvec3(inverseModel * glm::dvec4(ray.getDirection(), 0.0));
                double        localDirScale = glm::length(localDir);
                CADacomb::Ray localRay(localOrigin, localDir);
                contentPicker->setPickPixelScale(pixelSizeAtOrigin * localDirScale, pixelSizeSlope);

                CADacomb::AABB3 aabb     = contentPicker->getAABB(*content);
                double          aabbDist = 0.0;
                if (!intersectAABB(localRay, aabb, aabbDist))
                {
                    continue;
                }

                glm::dvec3 worldEntry = glm::dvec3(model * glm::dvec4(localRay.getOrigin() + localRay.getDirection() * aabbDist, 1.0));
                if (glm::length(worldEntry - ray.getOrigin()) >= closestDistance)
                {
                    continue;
                }

                PickResult candidate = contentPicker->pick(localRay, *content);
                if (!candidate.isHit())
                {
                    continue;
                }

                glm::dvec3 worldHit      = glm::dvec3(model * glm::dvec4(candidate.getHitPoint(), 1.0));
                double     worldDistance = glm::length(worldHit - ray.getOrigin());
                if (worldDistance < closestDistance)
                {
                    candidate.setHit(candidate.getAssetGuid(), candidate.getAssetType(), worldDistance, worldHit);
                    candidate.setContextRegionGuid(asset->getId());
                    closestDistance = worldDistance;
                    bestResult      = candidate;
                }
            }
        }
    }

    return bestResult;
}

std::vector<SelectionEntry> AssetPicker::pickFrustum(const SelectionFrustum& worldFrustum, const Project& project, RectSelectionContainment containment, RectSelectionVisibility visibility) const
{
    std::vector<SelectionEntry>                             result;
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = project.getSceneGraph().lock();
    std::vector<CADacomb::GUID>                             assetIds = graph ? graph->getAssets(project.getRootAssetId(), true) : std::vector<CADacomb::GUID>();

    std::vector<std::pair<std::shared_ptr<const Asset>, std::shared_ptr<const Asset>>> targets;
    for (const CADacomb::GUID& assetId : assetIds)
    {
        std::shared_ptr<const Asset> asset = project.getAsset(assetId);
        if (!asset)
        {
            continue;
        }

        if (asset->getVisible())
        {
            targets.emplace_back(asset, nullptr);
        }

        if (graph)
        {
            for (const CADacomb::GUID& contentId : RegionContentResolver::getLinkedContentIds(*graph, *asset))
            {
                std::shared_ptr<const Asset> content = project.getAsset(contentId);
                if (content && content->getVisible())
                {
                    targets.emplace_back(content, asset);
                }
            }
        }
    }

    if (visibility == RectSelectionVisibility::XRay)
    {
        for (const auto& targetPair : targets)
        {
            const std::shared_ptr<const Asset>& asset      = targetPair.first;
            const std::shared_ptr<const Asset>& hostRegion = targetPair.second;
            CADacomb::GUID                      regionId   = hostRegion ? hostRegion->getId() : CADacomb::GUID();

            auto typePicker = factory.create(asset->getType());
            if (!typePicker)
            {
                continue;
            }
            typePicker->setProject(&project);
            typePicker->setRegion(regionId);

            glm::dmat4         model        = hostRegion ? hostRegion->getWorldTransform() : asset->getWorldTransform();
            SelectionFrustum   localFrustum = worldFrustum.transformed(model);
            CADacomb::AABB3    aabb         = typePicker->getAABB(*asset);
            FrustumContainment aabbClass    = localFrustum.classifyAABB(aabb);
            if (aabbClass == FrustumContainment::Outside)
            {
                continue;
            }

            if (typePicker->supportsSubObjectFrustumPicking())
            {
                auto subSelection = typePicker->pickFrustum(localFrustum, *asset, containment);
                if (subSelection && !subSelection->isEmpty())
                {
                    SelectionEntry entry;
                    entry.setTargetGuid(asset->getId());
                    entry.setContextRegionGuid(regionId);
                    entry.addSubObject(subSelection);
                    result.push_back(std::move(entry));
                }
            }
            else if (containment == RectSelectionContainment::Touch || aabbClass == FrustumContainment::Inside)
            {
                SelectionEntry entry;
                entry.setTargetGuid(asset->getId());
                entry.setContextRegionGuid(regionId);
                result.push_back(std::move(entry));
            }
        }

        return result;
    }

    std::vector<std::shared_ptr<const Asset>>    candidateAssets;
    std::vector<CADacomb::GUID>                  candidateRegionIds;
    std::vector<std::unique_ptr<AssetRayPicker>> candidatePickers;
    std::vector<SelectionFrustum>                candidateFrustums;
    std::vector<FrustumContainment>              candidateContainment;
    SelectionVisibilityBuffer                    visibilityBuffer(256);

    for (const auto& targetPair : targets)
    {
        const std::shared_ptr<const Asset>& asset      = targetPair.first;
        const std::shared_ptr<const Asset>& hostRegion = targetPair.second;
        CADacomb::GUID                      regionId   = hostRegion ? hostRegion->getId() : CADacomb::GUID();

        auto typePicker = factory.create(asset->getType());
        if (!typePicker)
        {
            continue;
        }
        typePicker->setProject(&project);
        typePicker->setRegion(regionId);

        glm::dmat4         model        = hostRegion ? hostRegion->getWorldTransform() : asset->getWorldTransform();
        SelectionFrustum   localFrustum = worldFrustum.transformed(model);
        CADacomb::AABB3    aabb         = typePicker->getAABB(*asset);
        FrustumContainment aabbClass    = localFrustum.classifyAABB(aabb);
        if (aabbClass == FrustumContainment::Outside)
        {
            continue;
        }

        uint32_t candidateIndex = static_cast<uint32_t>(candidateAssets.size());
        if (typePicker->supportsSubObjectFrustumPicking())
        {
            typePicker->rasterizeForVisibility(localFrustum, *asset, candidateIndex, visibilityBuffer);
        }

        candidateAssets.push_back(asset);
        candidateRegionIds.push_back(regionId);
        candidatePickers.push_back(std::move(typePicker));
        candidateFrustums.push_back(localFrustum);
        candidateContainment.push_back(aabbClass);
    }

    for (size_t i = 0; i < candidateAssets.size(); i++)
    {
        const auto& asset      = candidateAssets[i];
        const auto& regionId   = candidateRegionIds[i];
        const auto& typePicker = candidatePickers[i];

        if (typePicker->supportsSubObjectFrustumPicking())
        {
            std::set<size_t> visibleIds = visibilityBuffer.collectVisibleSubObjects(static_cast<uint32_t>(i));
            if (visibleIds.empty())
            {
                continue;
            }

            auto subSelection = typePicker->buildVisibleSelection(candidateFrustums[i], *asset, containment, visibleIds);
            if (subSelection && !subSelection->isEmpty())
            {
                SelectionEntry entry;
                entry.setTargetGuid(asset->getId());
                entry.setContextRegionGuid(regionId);
                entry.addSubObject(subSelection);
                result.push_back(std::move(entry));
            }
        }
        else if (containment == RectSelectionContainment::Touch || candidateContainment[i] == FrustumContainment::Inside)
        {
            SelectionEntry entry;
            entry.setTargetGuid(asset->getId());
            entry.setContextRegionGuid(regionId);
            result.push_back(std::move(entry));
        }
    }

    return result;
}

bool AssetPicker::intersectAABB(const CADacomb::Ray& ray, const CADacomb::AABB3& aabb, double& outDistance)
{
    double tMin = 0.0;
    double tMax = std::numeric_limits<double>::max();

    const glm::dvec3& origin    = ray.getOrigin();
    const glm::dvec3& direction = ray.getDirection();
    const glm::dvec3& minCorner = aabb.getMin();
    const glm::dvec3& maxCorner = aabb.getMax();

    for (int axis = 0; axis < 3; axis++)
    {
        if (glm::abs(direction[axis]) < 1e-12)
        {
            if (origin[axis] < minCorner[axis] || origin[axis] > maxCorner[axis])
            {
                return false;
            }
        }
        else
        {
            double invD = 1.0 / direction[axis];
            double t0   = (minCorner[axis] - origin[axis]) * invD;
            double t1   = (maxCorner[axis] - origin[axis]) * invD;
            if (t0 > t1)
            {
                std::swap(t0, t1);
            }
            tMin = std::max(tMin, t0);
            tMax = std::min(tMax, t1);
            if (tMax < tMin)
            {
                return false;
            }
        }
    }

    outDistance = tMin;
    return true;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("AssetPicker/PicksInTransformedAssetSpace")
{
    Project project;
    auto    box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    project.addAsset(box);
    project.setAssetTransformation(box->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(10.0, 0.0, 0.0)) * glm::rotate(glm::dmat4(1.0), glm::radians(90.0), glm::dvec3(0.0, 0.0, 1.0)));

    auto asset = std::make_shared<Voxel1BitResource>();
    auto svo   = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(6, 4, 4), true);
    asset->setSVO(std::move(svo));
    project.addAsset(asset);
    REQUIRE(project.linkResource(box->getId(), asset->getId(), "Volume"));

    AssetPicker picker;

    // Rotated 90 degrees about Z: local (6.5, 4.5, 4.5) maps to world (10 - 4.5, 6.5, 4.5).
    PickResult hit = picker.pickRay(CADacomb::Ray(glm::dvec3(5.5, 20.0, 4.5), glm::dvec3(0.0, -1.0, 0.0)), project);
    REQUIRE(hit.isHit());
    CHECK(hit.getDistance() == Catch::Approx(13.0).margin(1e-6));
    CHECK(hit.getHitPoint().y == Catch::Approx(7.0).margin(1e-6));

    PickResult miss = picker.pickRay(CADacomb::Ray(glm::dvec3(6.5, 20.0, 4.5), glm::dvec3(0.0, -1.0, 0.0)), project);
    CHECK_FALSE(miss.isHit());
}

TEST_CASE("AssetPicker/SkipsHiddenAssets")
{
    Project project;
    auto    box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    project.addAsset(box);

    auto asset = std::make_shared<Voxel1BitResource>();
    auto svo   = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(4, 4, 4), true);
    asset->setSVO(std::move(svo));
    project.addAsset(asset);
    REQUIRE(project.linkResource(box->getId(), asset->getId(), "Volume"));

    AssetPicker picker;

    CADacomb::Ray ray(glm::dvec3(4.5, 20.0, 4.5), glm::dvec3(0.0, -1.0, 0.0));
    REQUIRE(picker.pickRay(ray, project).isHit());

    asset->setVisible(false);
    CHECK_FALSE(picker.pickRay(ray, project).isHit());
}

TEST_CASE("AssetPicker/PicksLinkedContentInHiddenBoxRegionAndSetsContextGuid")
{
    Project project;

    auto box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    box->setVisible(false);
    project.addAsset(box);
    REQUIRE(project.setAssetTransformation(box->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(10.0, 0.0, 0.0))));

    auto voxel = std::make_shared<Voxel1BitResource>();
    auto svo   = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(4, 4, 4), true);
    voxel->setSVO(std::move(svo));
    project.addAsset(voxel);
    REQUIRE(project.linkResource(box->getId(), voxel->getId(), "Volume"));

    AssetPicker   picker;
    CADacomb::Ray ray(glm::dvec3(14.5, 20.0, 4.5), glm::dvec3(0.0, -1.0, 0.0));
    PickResult    hit = picker.pickRay(ray, project);
    REQUIRE(hit.isHit());
    CHECK(hit.getAssetGuid() == voxel->getId());
    CHECK(hit.getContextRegionGuid() == box->getId());

    glm::dmat4       view = glm::lookAt(glm::dvec3(14.5, 20.0, 4.5), glm::dvec3(14.5, 4.5, 4.5), glm::dvec3(0.0, 0.0, -1.0));
    glm::dmat4       proj = glm::ortho(-6.0, 6.0, -6.0, 6.0, 0.1, 40.0);
    SelectionFrustum frustum(proj * view, glm::dvec2(-1.0, -1.0), glm::dvec2(1.0, 1.0));
    auto             frustumHits = picker.pickFrustum(frustum, project, RectSelectionContainment::Touch, RectSelectionVisibility::XRay);
    REQUIRE(frustumHits.size() == 1);
    CHECK(frustumHits[0].getTargetGuid() == voxel->getId());
    CHECK(frustumHits[0].getContextRegionGuid() == box->getId());
}
#endif