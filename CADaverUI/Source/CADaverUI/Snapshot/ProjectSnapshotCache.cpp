#include "Snapshot/ProjectSnapshotCache.h"

#include "Execution/GatedDatabase.h"
#include "Polyglot/Node.h"

ProjectSnapshotCache::ProjectSnapshotCache() {}

ProjectSnapshotCache::~ProjectSnapshotCache() {}

void ProjectSnapshotCache::refresh(GatedDatabase& gatedDatabase)
{
    size_t currentRevision = gatedDatabase.getStateRevision();
    if (valid && lastDatabase == &gatedDatabase && cachedRevision == currentRevision)
    {
        return;
    }

    Polyglot::Node response = gatedDatabase.execute({
      {    "type", "GetProjectSnapshot" },
      { "version",                    1 }
    });
    if (response.contains("type") && response["type"].asString() == "GetProjectSnapshot" && response.contains("snapshot"))
    {
        snapshot       = ProjectSnapshot::fromNode(response["snapshot"]);
        lastDatabase   = &gatedDatabase;
        cachedRevision = currentRevision;
        valid          = true;
    }
}

void ProjectSnapshotCache::invalidate()
{
    valid = false;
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
#endif
