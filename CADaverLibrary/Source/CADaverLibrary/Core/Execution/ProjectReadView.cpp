#include "Core/Execution/ProjectReadView.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/LockedAssetMetadata.h"

#include <algorithm>

ProjectReadView::ProjectReadView(const Project&                                       projectInput,
                                 const std::map<CADacomb::GUID, LockedAssetMetadata>& lockedAssetsInput,
                                 double                                               currentTimeInput,
                                 size_t                                               stateRevisionInput,
                                 size_t                                               topologyRevisionInput,
                                 size_t                                               transformRevisionInput)
  : project(projectInput)
  , lockedAssets(lockedAssetsInput)
  , currentTime(currentTimeInput)
  , stateRevision(stateRevisionInput)
  , topologyRevision(topologyRevisionInput)
  , transformRevision(transformRevisionInput)
{
    activeReaderCount++;
}

ProjectReadView::ProjectReadView(const Project&                                       projectInput,
                                 const std::map<CADacomb::GUID, LockedAssetMetadata>& lockedAssetsInput,
                                 double                                               currentTimeInput,
                                 size_t                                               stateRevisionInput,
                                 size_t                                               topologyRevisionInput,
                                 size_t                                               transformRevisionInput,
                                 std::shared_lock<std::shared_mutex>                  readLockInput,
                                 const std::shared_mutex*                             trackedMutexInput)
  : project(projectInput)
  , lockedAssets(lockedAssetsInput)
  , currentTime(currentTimeInput)
  , stateRevision(stateRevisionInput)
  , topologyRevision(topologyRevisionInput)
  , transformRevision(transformRevisionInput)
  , readLock(std::move(readLockInput))
  , trackedMutex(trackedMutexInput)
{
    if (trackedMutex != nullptr)
    {
        heldMutexes.push_back(trackedMutex);
    }
    activeReaderCount++;
}

ProjectReadView::~ProjectReadView()
{
    activeReaderCount--;
    if (trackedMutex != nullptr)
    {
        auto it = std::find(heldMutexes.rbegin(), heldMutexes.rend(), trackedMutex);
        if (it != heldMutexes.rend())
        {
            heldMutexes.erase(std::next(it).base());
        }
    }
}

const Asset* ProjectReadView::tryGetAsset(const CADacomb::GUID& id) const
{
    if (isLockedExclusive(id))
    {
        return nullptr;
    }

    std::shared_ptr<const Asset> asset = project.getAsset(id);
    return asset ? asset.get() : nullptr;
}

bool ProjectReadView::isLockedExclusive(const CADacomb::GUID& id) const
{
    return lockedAssets.find(id) != lockedAssets.end();
}

const LockedAssetMetadata* ProjectReadView::findLockedMetadata(const CADacomb::GUID& id) const
{
    std::map<CADacomb::GUID, LockedAssetMetadata>::const_iterator it = lockedAssets.find(id);
    if (it == lockedAssets.end())
    {
        return nullptr;
    }
    return &it->second;
}

const Project& ProjectReadView::getProject() const
{
    return project;
}

double ProjectReadView::getCurrentTime() const
{
    return currentTime;
}

size_t ProjectReadView::getStateRevision() const
{
    return stateRevision;
}

size_t ProjectReadView::getTopologyRevision() const
{
    return topologyRevision;
}

size_t ProjectReadView::getTransformRevision() const
{
    return transformRevision;
}

bool ProjectReadView::isInUse()
{
    return activeReaderCount.load() > 0;
}

bool ProjectReadView::isHoldingMutex(const std::shared_mutex& mutex)
{
    return std::find(heldMutexes.begin(), heldMutexes.end(), &mutex) != heldMutexes.end();
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ProjectReadView/LifecycleTracksActiveReader")
{
    Project                                       project;
    std::map<CADacomb::GUID, LockedAssetMetadata> locked;

    CHECK_FALSE(ProjectReadView::isInUse());
    {
        ProjectReadView view(project, locked, 1.5, 10, 4, 7);
        CHECK(ProjectReadView::isInUse());
        CHECK(view.getCurrentTime() == 1.5);
        CHECK(view.getStateRevision() == 10);
        CHECK(view.getTopologyRevision() == 4);
        CHECK(view.getTransformRevision() == 7);
    }
    CHECK_FALSE(ProjectReadView::isInUse());
}

TEST_CASE("ProjectReadView/ExclusiveLockBlocksAssetAccessAndExposesMetadata")
{
    Project project;
    auto    assetA = std::make_shared<TriangulationAsset>();
    assetA->setName("FreeMesh");
    auto assetB = std::make_shared<TriangulationAsset>();
    assetB->setName("BusyMesh");
    project.addAsset(assetA);
    project.addAsset(assetB);

    std::map<CADacomb::GUID, LockedAssetMetadata> locked;
    locked[assetB->getId()] = LockedAssetMetadata(assetB->getId(), "BusyMesh", "Triangulation", true, 0.5f);

    ProjectReadView view(project, locked, 0.0, 2, 2, 2);

    CHECK_FALSE(view.isLockedExclusive(assetA->getId()));
    CHECK(view.tryGetAsset(assetA->getId()) == assetA.get());
    CHECK(view.findLockedMetadata(assetA->getId()) == nullptr);

    CHECK(view.isLockedExclusive(assetB->getId()));
    CHECK(view.tryGetAsset(assetB->getId()) == nullptr);
    const LockedAssetMetadata* meta = view.findLockedMetadata(assetB->getId());
    REQUIRE(meta != nullptr);
    CHECK(meta->getName() == "BusyMesh");
    CHECK(meta->getProgress() == 0.5f);
}
#endif
