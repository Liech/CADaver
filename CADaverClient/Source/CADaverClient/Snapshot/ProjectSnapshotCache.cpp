#include "CADaverClient/Snapshot/ProjectSnapshotCache.h"

#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "Polyglot/Node.h"

#include <algorithm>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

struct ProjectSnapshotCache::DetailCacheState
{
    struct CachedEntry
    {
        uint64_t       effectiveRevision = 0;
        Polyglot::Node data;
    };

    GatedDatabase*                               database = nullptr;
    std::unordered_map<std::string, CachedEntry> entries;

    AssetDetailQuery query(const CADacomb::GUID& assetGuid, uint64_t effectiveRevision)
    {
        std::string                                                  key = assetGuid.toString();
        std::unordered_map<std::string, CachedEntry>::const_iterator it  = entries.find(key);
        if (it != entries.end() && it->second.effectiveRevision == effectiveRevision)
        {
            return AssetDetailQuery::succeeded(it->second.data);
        }

        if (!database)
        {
            return AssetDetailQuery::failed();
        }

        Polyglot::Node response = database->execute({
          {      "type", "GetAssetInfo" },
          {   "version",              1 },
          { "assetGuid",            key }
        });
        if (!response.contains("type") || response["type"].asString() != "GetAssetInfo")
        {
            return AssetDetailQuery::failed();
        }

        entries[key] = CachedEntry{ effectiveRevision, response };
        return AssetDetailQuery::succeeded(response);
    }
};

namespace
{
    uint64_t hashMix(uint64_t hash, uint64_t value)
    {
        hash ^= value;
        hash *= 1099511628211ULL;
        return hash;
    }

    uint64_t hashString(uint64_t hash, const std::string& text)
    {
        for (unsigned char ch : text)
        {
            hash = hashMix(hash, static_cast<uint64_t>(ch));
        }
        return hashMix(hash, 0xFFULL);
    }
}

ProjectSnapshotCache::ProjectSnapshotCache()
  : detailCache(std::make_shared<DetailCacheState>())
{
}

ProjectSnapshotCache::~ProjectSnapshotCache() {}

uint64_t ProjectSnapshotCache::computeEffectiveRevision(const ProjectSnapshot& snapshot, const AssetSnapshot& asset)
{
    uint64_t hash = 14695981039346656037ULL;
    hash          = hashMix(hash, static_cast<uint64_t>(asset.getRevision()));

    std::unordered_set<std::string> visited;
    std::queue<CADacomb::GUID>      frontier;
    visited.insert(asset.getId().toString());
    frontier.push(asset.getId());

    std::vector<std::pair<std::string, uint64_t>> related;
    while (!frontier.empty())
    {
        CADacomb::GUID current = frontier.front();
        frontier.pop();

        for (const ConnectionSnapshot& conn : snapshot.getConnections())
        {
            if (conn.getParentNodeId() != current && conn.getChildNodeId() != current)
            {
                continue;
            }

            CADacomb::GUID neighbor = (conn.getParentNodeId() == current) ? conn.getChildNodeId() : conn.getParentNodeId();
            std::string    key      = neighbor.toString();
            if (visited.find(key) != visited.end())
            {
                continue;
            }
            visited.insert(key);

            std::optional<AssetSnapshot> neighborSnap = snapshot.findAsset(neighbor);
            if (!neighborSnap.has_value())
            {
                continue;
            }

            related.emplace_back(key, static_cast<uint64_t>(neighborSnap->getRevision()));
            if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link || current == asset.getId())
            {
                frontier.push(neighbor);
            }
        }
    }

    std::sort(related.begin(), related.end());
    for (const std::pair<std::string, uint64_t>& entry : related)
    {
        hash = hashString(hash, entry.first);
        hash = hashMix(hash, entry.second);
    }
    return hash;
}

void ProjectSnapshotCache::wireDetailProviders()
{
    std::unordered_set<std::string> liveIds;
    liveIds.reserve(snapshot.getAssets().size());
    for (const AssetSnapshot& asset : snapshot.getAssets())
    {
        liveIds.insert(asset.getId().toString());
    }

    for (auto it = detailCache->entries.begin(); it != detailCache->entries.end();)
    {
        if (liveIds.find(it->first) == liveIds.end())
        {
            it = detailCache->entries.erase(it);
        }
        else
        {
            ++it;
        }
    }

    std::weak_ptr<DetailCacheState> weakCache = detailCache;
    for (const AssetSnapshot& asset : snapshot.getAssets())
    {
        CADacomb::GUID assetId           = asset.getId();
        uint64_t       effectiveRevision = computeEffectiveRevision(snapshot, asset);
        snapshot.setAssetDetailProvider(assetId,
                                        [weakCache, assetId, effectiveRevision]() -> AssetDetailQuery
                                        {
                                            std::shared_ptr<DetailCacheState> locked = weakCache.lock();
                                            if (!locked)
                                            {
                                                return AssetDetailQuery::failed();
                                            }
                                            return locked->query(assetId, effectiveRevision);
                                        });
        snapshot.setAssetBulkViewProvider(assetId,
                                          [weakCache, assetId]() -> std::unique_ptr<BulkViewRAII>
                                          {
                                              std::shared_ptr<DetailCacheState> locked = weakCache.lock();
                                              if (!locked || !locked->database)
                                              {
                                                  return nullptr;
                                              }
                                              return locked->database->getBulkView(assetId);
                                          });
        snapshot.setAssetSelectionViewProvider(assetId,
                                               [weakCache, assetId]() -> std::unique_ptr<SelectionViewRAII>
                                               {
                                                   std::shared_ptr<DetailCacheState> locked = weakCache.lock();
                                                   if (!locked || !locked->database)
                                                   {
                                                       return nullptr;
                                                   }
                                                   return locked->database->getSelectionView(assetId);
                                               });
    }
}

void ProjectSnapshotCache::refresh(GatedDatabase& gatedDatabase)
{
    size_t currentRevision = gatedDatabase.getStateRevision();
    if (valid && lastDatabase == &gatedDatabase && cachedRevision == currentRevision)
    {
        return;
    }

    if (lastDatabase != &gatedDatabase)
    {
        detailCache->entries.clear();
    }
    detailCache->database = &gatedDatabase;

    Polyglot::Node response = gatedDatabase.execute({
      {    "type", "GetProjectSnapshot" },
      { "version",                    1 }
    });
    if (response.contains("type") && response["type"].asString() == "GetProjectSnapshot" && response.contains("snapshot"))
    {
        snapshot = ProjectSnapshot::fromNode(response["snapshot"]);
        snapshot.setStateRevision(currentRevision);
        lastDatabase   = &gatedDatabase;
        cachedRevision = currentRevision;
        valid          = true;
        wireDetailProviders();
    }
}

void ProjectSnapshotCache::invalidate()
{
    valid = false;
    detailCache->entries.clear();
}

bool ProjectSnapshotCache::isValid() const
{
    return valid;
}

size_t ProjectSnapshotCache::getCachedRevision() const
{
    return cachedRevision;
}

const ProjectSnapshot& ProjectSnapshotCache::getSnapshot() const
{
    return snapshot;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ProjectSnapshotCache/RefreshesOnlyOnStateRevisionChange")
{
    GatedDatabase gatedDatabase;
    size_t        snapshotCallCount = 0;
    gatedDatabase.setOnExecuteCommandCallback(
      [&snapshotCallCount](const Polyglot::Node& cmd) -> bool
      {
          if (cmd.contains("type") && cmd["type"].asString() == "GetProjectSnapshot")
          {
              snapshotCallCount++;
          }
          return true;
      });

    ProjectSnapshotCache cache;
    CHECK_FALSE(cache.isValid());

    cache.refresh(gatedDatabase);
    CHECK(cache.isValid());
    CHECK(snapshotCallCount == 1u);
    CHECK(cache.getSnapshot().getAssets().empty());

    // Repeated idle refreshes execute 0 commands.
    cache.refresh(gatedDatabase);
    cache.refresh(gatedDatabase);
    CHECK(snapshotCallCount == 1u);

    // Mutating backend bumps stateRevision and triggers exactly 1 refresh.
    REQUIRE(gatedDatabase
              .execute({
                {      "type", "GenerateCube" },
                {   "version",              1 },
                { "assetName",      "BoxItem" }
    })["type"]
              .asString() == "GenerateCube");

    cache.refresh(gatedDatabase);
    CHECK(snapshotCallCount == 2u);
    CHECK(cache.getSnapshot().getAssets().size() == 1u);
    CHECK(cache.getSnapshot().getAssets()[0].getName() == "BoxItem");

    cache.refresh(gatedDatabase);
    CHECK(snapshotCallCount == 2u);
}

TEST_CASE("ProjectSnapshotCache/LazyDetailQueryCachesAndInvalidatesPerAsset")
{
    GatedDatabase gatedDatabase;
    size_t        infoCallCount = 0;
    gatedDatabase.setOnExecuteCommandCallback(
      [&infoCallCount](const Polyglot::Node& cmd) -> bool
      {
          if (cmd.contains("type") && cmd["type"].asString() == "GetAssetInfo")
          {
              infoCallCount++;
          }
          return true;
      });

    REQUIRE(gatedDatabase
              .execute({
                {      "type", "GenerateCube" },
                {   "version",              1 },
                { "assetName",         "BoxA" }
    })["type"]
              .asString() == "GenerateCube");
    REQUIRE(gatedDatabase
              .execute({
                {      "type", "GenerateCube" },
                {   "version",              1 },
                { "assetName",         "BoxB" }
    })["type"]
              .asString() == "GenerateCube");

    std::optional<AssetSnapshot> copiedAssetA;
    {
        ProjectSnapshotCache cache;
        cache.refresh(gatedDatabase);
        CHECK(infoCallCount == 0u);
        REQUIRE(cache.getSnapshot().getAssets().size() == 2u);

        CADacomb::GUID idA;
        CADacomb::GUID idB;
        for (const AssetSnapshot& asset : cache.getSnapshot().getAssets())
        {
            if (asset.getName() == "BoxA")
            {
                idA = asset.getId();
            }
            else if (asset.getName() == "BoxB")
            {
                idB = asset.getId();
            }
        }
        REQUIRE_FALSE(idA.isEmpty());
        REQUIRE_FALSE(idB.isEmpty());

        std::optional<AssetSnapshot> snapA = cache.getSnapshot().findAsset(idA);
        REQUIRE(snapA.has_value());
        copiedAssetA = snapA;

        AssetDetailQuery q1 = snapA->getDetails();
        CHECK(q1.isSuccess());
        CHECK(q1.getData()["triangleCount"].asSize() == 12u);
        CHECK(infoCallCount == 1u);

        // Second query hits cache (0 extra commands).
        AssetDetailQuery q2 = snapA->getDetails();
        CHECK(q2.isSuccess());
        CHECK(infoCallCount == 1u);

        // Adding another unrelated asset refreshes snapshot, but BoxA's cached details survive.
        REQUIRE(gatedDatabase
                  .execute({
                    {      "type", "GenerateCube" },
                    {   "version",              1 },
                    { "assetName",         "BoxC" }
        })["type"]
                  .asString() == "GenerateCube");
        cache.refresh(gatedDatabase);

        AssetDetailQuery q3 = cache.getSnapshot().findAsset(idA)->getDetails();
        CHECK(q3.isSuccess());
        CHECK(infoCallCount == 1u);
    }

    // After cache destruction, copied AssetSnapshot safely reports failure.
    REQUIRE(copiedAssetA.has_value());
    CHECK_FALSE(copiedAssetA->getDetails().isSuccess());
}
#endif
