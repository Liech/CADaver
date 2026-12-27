#include "CADaverClient/CadaverClient.h"

CadaverClient::CadaverClient()
  : undoStack(gatedDatabase)
{
    commandRateCounter.attach(gatedDatabase);
}

CadaverClient::~CadaverClient() {}

void CadaverClient::refreshSnapshot()
{
    snapshotCache.refresh(gatedDatabase);
}

void CadaverClient::updateCommandRate()
{
    commandRateCounter.update();
}

double CadaverClient::getCommandsPerSecond() const
{
    return commandRateCounter.getCommandsPerSecond();
}

Defer& CadaverClient::getDefer()
{
    return defer;
}

const Defer& CadaverClient::getDefer() const
{
    return defer;
}

FrameCommandQueue& CadaverClient::getCommandQueue()
{
    return commandQueue;
}

const FrameCommandQueue& CadaverClient::getCommandQueue() const
{
    return commandQueue;
}

GatedDatabase& CadaverClient::getGatedDatabase()
{
    return gatedDatabase;
}

const GatedDatabase& CadaverClient::getGatedDatabase() const
{
    return gatedDatabase;
}

UndoStack& CadaverClient::getUndoStack()
{
    return undoStack;
}

const UndoStack& CadaverClient::getUndoStack() const
{
    return undoStack;
}

ProjectSnapshotCache& CadaverClient::getSnapshotCache()
{
    return snapshotCache;
}

const ProjectSnapshotCache& CadaverClient::getSnapshotCache() const
{
    return snapshotCache;
}

const ProjectSnapshot& CadaverClient::getProjectSnapshot() const
{
    return snapshotCache.getSnapshot();
}

#ifdef ISTESTPROJECT
#include "Core/Execution/ProjectReadView.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadaverClient/OwnsCoreStateAndRefreshesSnapshot")
{
    CadaverClient client;
    CHECK_FALSE(client.getSnapshotCache().isValid());

    client.refreshSnapshot();
    CHECK(client.getSnapshotCache().isValid());
    CHECK(client.getProjectSnapshot().getAssets().empty());

    Polyglot::Node res = client.getGatedDatabase().execute({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",   "ClientCube" }
    });
    REQUIRE(res["type"].asString() == "GenerateCube");

    client.refreshSnapshot();
    REQUIRE(client.getProjectSnapshot().getAssets().size() == 1u);
    CHECK(client.getProjectSnapshot().getAssets()[0].getName() == "ClientCube");
}

TEST_CASE("CadaverClient/EnqueuesAndProcessesCommandsWithReadView")
{
    CadaverClient client;
    client.getCommandQueue().enqueue({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",   "QueuedCube" }
    });
    CHECK(client.getCommandQueue().getPendingCount() == 1u);

    CHECK(client.getCommandQueue().process(client.getGatedDatabase()) == 1u);
    CHECK(client.getCommandQueue().isEmpty());

    std::unique_ptr<ProjectReadView> view = client.getGatedDatabase().getReadView();
    REQUIRE(view != nullptr);
    CHECK(view->getProject().getAssetCount() == 1u);
}
#endif
