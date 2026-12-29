#include "CADaverClient/CadaverClient.h"

#include "CADaverClient/Execution/LocalSequencer.h"

CadaverClient::CadaverClient()
  : mainThreadId(std::this_thread::get_id())
  , undoStack(gatedDatabase)
{
    std::unique_ptr<LocalSequencer> localSequencer = std::make_unique<LocalSequencer>(gatedDatabase);
    localSequencer->setWaitCallback(
      [this]()
      {
          if (std::this_thread::get_id() == mainThreadId)
          {
              commandQueue.process(*sequencer);
          }
          else
          {
              commandQueue.waitUntilFlushed();
          }
      });
    sequencer = std::move(localSequencer);
    gatedDatabase.setLocalClientId(sequencer->getLocalClientId());
    commandRateCounter.attach(gatedDatabase);
    workspace.getTaskRegistry().setDispatchCallback([this](std::function<void()> fn) { defer.defer(std::move(fn)); });
    gatedDatabase.setTaskCallbacks([this](const CADacomb::GUID& taskGuid, const std::string& operationName, const std::string& displayName, const std::vector<CADacomb::GUID>& assetGuids)
                                   { workspace.getTaskRegistry().registerTask(taskGuid, operationName, displayName, assetGuids); },
                                   [this](const CADacomb::GUID& taskGuid) { workspace.getTaskRegistry().unregisterTask(taskGuid); });
}

CadaverClient::~CadaverClient()
{
    commandQueue.abortWaiters();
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

CommandSequencer& CadaverClient::getSequencer()
{
    return *sequencer;
}

const CommandSequencer& CadaverClient::getSequencer() const
{
    return *sequencer;
}

Workspace& CadaverClient::getWorkspace()
{
    return workspace;
}

const Workspace& CadaverClient::getWorkspace() const
{
    return workspace;
}

UndoStack& CadaverClient::getUndoStack()
{
    return undoStack;
}

const UndoStack& CadaverClient::getUndoStack() const
{
    return undoStack;
}

#ifdef ISTESTPROJECT
#include "Core/Execution/ProjectReadView.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadaverClient/EnqueuesAndProcessesCommandsWithReadView")
{
    CadaverClient client;
    client.getCommandQueue().enqueue({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                        "QueuedCube" }
    });
    CHECK(client.getCommandQueue().getPendingCount() == 1u);

    CHECK(client.getCommandQueue().process(client.getGatedDatabase()) == 1u);
    CHECK(client.getCommandQueue().isEmpty());

    std::unique_ptr<ProjectReadView> view = client.getGatedDatabase().getReadView();
    REQUIRE(view != nullptr);
    CHECK(view->getProject().getAssetCount() == 1u);
}

#include <atomic>
#include <chrono>

TEST_CASE("CadaverClient/DestructionUnblocksWaitingBackgroundScript")
{
    std::atomic<bool> waiting{ false };
    std::atomic<bool> caughtAbort{ false };

    {
        CadaverClient client;
        client.getWorkspace().getTaskRegistry().runAsync("TestWait",
                                                         "Waiting Task",
                                                         [&client, &waiting, &caughtAbort]()
                                                         {
                                                             client.getCommandQueue().enqueueTracked({
                                                               {      "type",                      "GenerateCube" },
                                                               {   "version",                                   1 },
                                                               { "assetGuid", CADacomb::GUID::random().toString() },
                                                               { "assetName",                      "NeverFlushed" }
                                                             });
                                                             waiting.store(true);
                                                             try
                                                             {
                                                                 client.getSequencer().wait();
                                                             }
                                                             catch (const std::runtime_error&)
                                                             {
                                                                 caughtAbort.store(true);
                                                             }
                                                         });

        while (!waiting.load())
        {
            std::this_thread::yield();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    CHECK(caughtAbort.load());
}
#endif
