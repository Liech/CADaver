#include "Core/Execution/AssetLocks.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"

AssetLocks::AssetLocks() {}

AssetLocks::~AssetLocks() {}

std::vector<AssetAccessRequest> AssetLocks::deduplicateRequests(const std::vector<AssetAccessRequest>& rawRequests)
{
    std::vector<AssetAccessRequest> deduplicated;
    for (const AssetAccessRequest& req : rawRequests)
    {
        bool merged = false;
        for (AssetAccessRequest& existing : deduplicated)
        {
            if (existing.getAssetGuid() == req.getAssetGuid())
            {
                AssetAccessMode stricter = existing.getMode();
                if (req.getMode() == AssetAccessMode::ExclusiveWrite || (req.getMode() == AssetAccessMode::SharedRead && stricter == AssetAccessMode::SnapshotCopy))
                {
                    stricter = req.getMode();
                }
                existing = AssetAccessRequest(existing.getAssetGuid(), stricter);
                merged   = true;
                break;
            }
        }
        if (!merged)
        {
            deduplicated.push_back(req);
        }
    }
    return deduplicated;
}

bool AssetLocks::hasConflict(const std::vector<AssetAccessRequest>& requests, CADacomb::GUID& outConflictingGuid) const
{
    for (const AssetAccessRequest& request : requests)
    {
        const CADacomb::GUID& guid = request.getAssetGuid();
        if (exclusiveLockedAssets.count(guid) > 0)
        {
            outConflictingGuid = guid;
            return true;
        }

        if (request.getMode() == AssetAccessMode::ExclusiveWrite && sharedReadLockCounts.count(guid) > 0)
        {
            outConflictingGuid = guid;
            return true;
        }
    }
    return false;
}

void AssetLocks::acquire(const std::vector<AssetAccessRequest>& requests, const Project& project, std::vector<CADacomb::GUID>& outSharedGuids, std::vector<CADacomb::GUID>& outExclusiveGuids)
{
    for (const AssetAccessRequest& request : requests)
    {
        const CADacomb::GUID& guid = request.getAssetGuid();
        if (request.getMode() == AssetAccessMode::SharedRead)
        {
            sharedReadLockCounts[guid]++;
            outSharedGuids.push_back(guid);
        }
        else if (request.getMode() == AssetAccessMode::ExclusiveWrite)
        {
            std::shared_ptr<const Asset> asset = project.getAsset(guid);
            if (asset)
            {
                exclusiveLockedAssets[guid] = LockedAssetMetadata(asset->getId(), asset->getName(), asset->getType(), asset->getVisible(), 0.0f);
                outExclusiveGuids.push_back(guid);
            }
        }
    }
}

void AssetLocks::release(const std::vector<CADacomb::GUID>& sharedGuids, const std::vector<CADacomb::GUID>& exclusiveGuids)
{
    for (const CADacomb::GUID& guid : sharedGuids)
    {
        auto it = sharedReadLockCounts.find(guid);
        if (it != sharedReadLockCounts.end())
        {
            if (it->second <= 1u)
            {
                sharedReadLockCounts.erase(it);
            }
            else
            {
                it->second--;
            }
        }
    }

    for (const CADacomb::GUID& guid : exclusiveGuids)
    {
        exclusiveLockedAssets.erase(guid);
    }
}

const std::map<CADacomb::GUID, LockedAssetMetadata>& AssetLocks::getExclusiveLockedAssets() const
{
    return exclusiveLockedAssets;
}

#ifdef ISTESTPROJECT
#include "Core/Execution/Command.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

#include "Geometry/Triangulation/TriangulationAsset.h"
#include <catch2/catch_test_macros.hpp>
#include <future>
#include <mutex>
#include <thread>

namespace
{
    class BlockingLockTestCommand : public Command
    {
      public:
        BlockingLockTestCommand(AssetAccessMode modeInput, std::shared_ptr<std::promise<void>> startedPromise, std::shared_future<void> releaseFuture)
          : mode(modeInput)
          , started(std::move(startedPromise))
          , release(std::move(releaseFuture))
        {
        }

        std::string getType() const override
        {
            return "BlockingLockTest";
        }

        int getVersion() const override
        {
            return 1;
        }

        std::string getDescription() const override
        {
            return "Test command holding an async asset lock until released.";
        }

        std::vector<AssetAccessRequest> getRequiredAssets(const Database&) const override
        {
            return { AssetAccessRequest(assetGuid, mode) };
        }

        void setInput(const Polyglot::Node& node) override
        {
            assetGuid = CADacomb::GUID(node["assetGuid"].asString());
        }

        void execute(Database& db) override
        {
            started->set_value();
            release.wait();
            if (mode == AssetAccessMode::ExclusiveWrite)
            {
                if (auto asset = db.getProject().getAsset(assetGuid))
                {
                    asset->setName("MutatedInPlace");
                }
            }
        }

      private:
        CADacomb::GUID                      assetGuid;
        AssetAccessMode                     mode = AssetAccessMode::SharedRead;
        std::shared_ptr<std::promise<void>> started;
        std::shared_future<void>            release;
    };
}

TEST_CASE("AssetLocks/SharedReadAndExclusiveWriteAsyncLocks")
{
    GatedDatabase  gatedDatabase;
    CADacomb::GUID cubeId = CADacomb::GUID::random();
    REQUIRE_NOTHROW(gatedDatabase.execute({
      {      "type",    "GenerateCube" },
      {   "version",                 1 },
      { "assetGuid", cubeId.toString() },
      { "assetName",      "LockedCube" }
    }));

    std::mutex                         deferredMutex;
    std::vector<std::function<void()>> deferredCompletions;
    gatedDatabase.setDispatchCallback(
      [&deferredMutex, &deferredCompletions](std::function<void()> task)
      {
          std::lock_guard<std::mutex> lock(deferredMutex);
          deferredCompletions.push_back(std::move(task));
      });

    auto drainDeferred = [&deferredMutex, &deferredCompletions]()
    {
        std::vector<std::function<void()>> toRun;
        while (toRun.empty())
        {
            {
                std::lock_guard<std::mutex> lock(deferredMutex);
                toRun.swap(deferredCompletions);
            }
            if (toRun.empty())
            {
                std::this_thread::yield();
            }
        }
        for (auto& fn : toRun)
        {
            fn();
        }
    };

    // 1. SharedRead: asset stays readable via ProjectReadView, mutating RenameAsset is blocked with AssetLocked.
    {
        auto               startedPromise = std::make_shared<std::promise<void>>();
        std::future<void>  startedFuture  = startedPromise->get_future();
        std::promise<void> releasePromise;
        auto               releaseFuture = releasePromise.get_future().share();

        gatedDatabase.getCommandFactory().registerCommand(
          "BlockingLockTest", [startedPromise, releaseFuture]() { return std::make_unique<BlockingLockTestCommand>(AssetAccessMode::SharedRead, startedPromise, releaseFuture); });

        auto asyncFuture = gatedDatabase.executeAsync({
          {      "type", "BlockingLockTest" },
          {   "version",                  1 },
          { "assetGuid",  cubeId.toString() }
        });
        startedFuture.wait();

        {
            std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
            CHECK_FALSE(view->isLockedExclusive(cubeId));
            REQUIRE(view->tryGetAsset(cubeId) != nullptr);
            CHECK(view->tryGetAsset(cubeId)->getName() == "LockedCube");
        }

        CHECK_THROWS_AS(gatedDatabase.execute({
                          {    "type",     "RenameAsset" },
                          { "version",                 1 },
                          {   "asset", cubeId.toString() },
                          {    "name",      "ShouldFail" }
        }),
                        std::runtime_error);

        releasePromise.set_value();
        drainDeferred();
        REQUIRE_NOTHROW(asyncFuture.get());
    }

    // 2. ExclusiveWrite: ProjectReadView hides CPU asset & exposes LockedAssetMetadata, mutates in-place without abduction.
    {
        auto               startedPromise = std::make_shared<std::promise<void>>();
        std::future<void>  startedFuture  = startedPromise->get_future();
        std::promise<void> releasePromise;
        auto               releaseFuture = releasePromise.get_future().share();

        gatedDatabase.getCommandFactory().registerCommand(
          "BlockingLockTest", [startedPromise, releaseFuture]() { return std::make_unique<BlockingLockTestCommand>(AssetAccessMode::ExclusiveWrite, startedPromise, releaseFuture); });

        auto asyncFuture = gatedDatabase.executeAsync({
          {      "type", "BlockingLockTest" },
          {   "version",                  1 },
          { "assetGuid",  cubeId.toString() }
        });
        startedFuture.wait();

        {
            std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
            CHECK(view->isLockedExclusive(cubeId));
            CHECK(view->tryGetAsset(cubeId) == nullptr);
            const LockedAssetMetadata* meta = view->findLockedMetadata(cubeId);
            REQUIRE(meta != nullptr);
            CHECK(meta->getName() == "LockedCube");
            CHECK(meta->getType() == "Triangulation");
        }

        releasePromise.set_value();
        drainDeferred();
        REQUIRE_NOTHROW(asyncFuture.get());

        std::unique_ptr<ProjectReadView> viewAfter = gatedDatabase.getReadView();
        CHECK_FALSE(viewAfter->isLockedExclusive(cubeId));
        REQUIRE(viewAfter->tryGetAsset(cubeId) != nullptr);
        CHECK(viewAfter->tryGetAsset(cubeId)->getName() == "MutatedInPlace");
    }
}

TEST_CASE("AssetLocks/ConflictMatrixSharedAndExclusive")
{
    Project project;
    auto    asset = std::make_shared<TriangulationAsset>();
    asset->setName("MatrixMesh");
    project.addAsset(asset);
    const CADacomb::GUID id = asset->getId();

    AssetLocks     locks;
    CADacomb::GUID conflict;

    // 1. SharedRead + SharedRead allowed; SharedRead + ExclusiveWrite blocked.
    std::vector<CADacomb::GUID> shared1;
    std::vector<CADacomb::GUID> excl1;
    locks.acquire({ AssetAccessRequest(id, AssetAccessMode::SharedRead) }, project, shared1, excl1);
    CHECK_FALSE(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::SharedRead) }, conflict));
    CHECK(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::ExclusiveWrite) }, conflict));
    CHECK(conflict == id);

    std::vector<CADacomb::GUID> shared2;
    std::vector<CADacomb::GUID> excl2;
    locks.acquire({ AssetAccessRequest(id, AssetAccessMode::SharedRead) }, project, shared2, excl2);
    locks.release(shared1, excl1);
    CHECK(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::ExclusiveWrite) }, conflict));
    locks.release(shared2, excl2);
    CHECK_FALSE(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::ExclusiveWrite) }, conflict));

    // 2. ExclusiveWrite blocks both SharedRead and ExclusiveWrite.
    std::vector<CADacomb::GUID> shared3;
    std::vector<CADacomb::GUID> excl3;
    locks.acquire({ AssetAccessRequest(id, AssetAccessMode::ExclusiveWrite) }, project, shared3, excl3);
    conflict = CADacomb::GUID();
    CHECK(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::SharedRead) }, conflict));
    CHECK(conflict == id);
    conflict = CADacomb::GUID();
    CHECK(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::ExclusiveWrite) }, conflict));
    CHECK(conflict == id);

    locks.release(shared3, excl3);
    CHECK_FALSE(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::SharedRead) }, conflict));
    CHECK_FALSE(locks.hasConflict({ AssetAccessRequest(id, AssetAccessMode::ExclusiveWrite) }, conflict));
}
#endif
