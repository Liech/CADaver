#include "CADaverClient/Execution/FrameCommandQueue.h"

#include "CADaverClient/Execution/CommandSequencer.h"
#include "Core/Execution/GatedDatabase.h"

#include <algorithm>
#include <stdexcept>
#include <string>

FrameCommandQueue::FrameCommandQueue() {}

FrameCommandQueue::~FrameCommandQueue()
{
    abortWaiters();
}

void FrameCommandQueue::enqueue(const Polyglot::Node& command)
{
    std::lock_guard<std::mutex> lock(mutex);
    nextEnqueueGeneration++;
    if (!pendingCommands.empty() && !pendingCommands.back().second && canMerge(pendingCommands.back().first, command))
    {
        pendingCommands.back().first = command;
        return;
    }
    pendingCommands.emplace_back(command, nullptr);
}

std::future<void> FrameCommandQueue::enqueueTracked(const Polyglot::Node& command)
{
    auto              promise = std::make_shared<std::promise<void>>();
    std::future<void> future  = promise->get_future();

    std::lock_guard<std::mutex> lock(mutex);
    if (aborted)
    {
        promise->set_exception(std::make_exception_ptr(std::runtime_error("Command queue aborted")));
        return future;
    }
    nextEnqueueGeneration++;
    pendingCommands.emplace_back(command, promise);
    return future;
}

size_t FrameCommandQueue::process(GatedDatabase& gatedDatabase)
{
    std::vector<std::pair<Polyglot::Node, std::shared_ptr<std::promise<void>>>> toExecute;
    uint64_t                                                                    batchGeneration = 0;
    {
        std::lock_guard<std::mutex> lock(mutex);
        toExecute.swap(pendingCommands);
        batchGeneration = nextEnqueueGeneration;
    }

    struct FlushGuard
    {
        std::mutex&              mutex;
        std::condition_variable& flushCv;
        uint64_t&                flushedGeneration;
        uint64_t                 batchGeneration;

        ~FlushGuard()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                flushedGeneration = std::max(flushedGeneration, batchGeneration);
            }
            flushCv.notify_all();
        }
    } guard{ mutex, flushCv, flushedGeneration, batchGeneration };

    for (auto& item : toExecute)
    {
        if (item.second)
        {
            try
            {
                gatedDatabase.execute(item.first);
                item.second->set_value();
            }
            catch (const std::exception&)
            {
                item.second->set_exception(std::current_exception());
            }
        }
        else
        {
            gatedDatabase.execute(item.first);
        }
    }

    return toExecute.size();
}

size_t FrameCommandQueue::process(CommandSequencer& sequencer)
{
    std::vector<std::pair<Polyglot::Node, std::shared_ptr<std::promise<void>>>> toExecute;
    uint64_t                                                                    batchGeneration = 0;
    {
        std::lock_guard<std::mutex> lock(mutex);
        toExecute.swap(pendingCommands);
        batchGeneration = nextEnqueueGeneration;
    }

    struct FlushGuard
    {
        std::mutex&              mutex;
        std::condition_variable& flushCv;
        uint64_t&                flushedGeneration;
        uint64_t                 batchGeneration;

        ~FlushGuard()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                flushedGeneration = std::max(flushedGeneration, batchGeneration);
            }
            flushCv.notify_all();
        }
    } guard{ mutex, flushCv, flushedGeneration, batchGeneration };

    for (auto& item : toExecute)
    {
        if (item.second)
        {
            try
            {
                sequencer.submitAndExecute(item.first);
                item.second->set_value();
            }
            catch (const std::exception&)
            {
                item.second->set_exception(std::current_exception());
            }
        }
        else
        {
            sequencer.submitAndExecute(item.first);
        }
    }

    return toExecute.size();
}

void FrameCommandQueue::waitUntilFlushed()
{
    std::unique_lock<std::mutex> lock(mutex);
    const uint64_t               targetGen = nextEnqueueGeneration;
    flushCv.wait(lock, [this, targetGen]() { return aborted || flushedGeneration >= targetGen; });
    if (aborted)
    {
        throw std::runtime_error("Command queue aborted");
    }
}

void FrameCommandQueue::abortWaiters()
{
    std::vector<std::pair<Polyglot::Node, std::shared_ptr<std::promise<void>>>> dropped;
    {
        std::lock_guard<std::mutex> lock(mutex);
        aborted = true;
        dropped.swap(pendingCommands);
        flushedGeneration = nextEnqueueGeneration;
    }
    flushCv.notify_all();

    for (auto& item : dropped)
    {
        if (item.second)
        {
            item.second->set_exception(std::make_exception_ptr(std::runtime_error("Command queue aborted")));
        }
    }
}

void FrameCommandQueue::clear()
{
    std::vector<std::pair<Polyglot::Node, std::shared_ptr<std::promise<void>>>> dropped;
    {
        std::lock_guard<std::mutex> lock(mutex);
        dropped.swap(pendingCommands);
        flushedGeneration = nextEnqueueGeneration;
    }
    flushCv.notify_all();

    for (auto& item : dropped)
    {
        if (item.second)
        {
            item.second->set_exception(std::make_exception_ptr(std::runtime_error("Command queue cleared")));
        }
    }
}

bool FrameCommandQueue::isEmpty() const
{
    std::lock_guard<std::mutex> lock(mutex);
    return pendingCommands.empty();
}

size_t FrameCommandQueue::getPendingCount() const
{
    std::lock_guard<std::mutex> lock(mutex);
    return pendingCommands.size();
}

bool FrameCommandQueue::canMerge(const Polyglot::Node& existing, const Polyglot::Node& incoming)
{
    if (!existing.isMap() || !incoming.isMap())
    {
        return false;
    }

    if (!existing.contains("type") || !incoming.contains("type") || !existing.contains("mergeGuid") || !incoming.contains("mergeGuid"))
    {
        return false;
    }

    if (!existing["type"].isString() || !incoming["type"].isString() || !existing["mergeGuid"].isString() || !incoming["mergeGuid"].isString())
    {
        return false;
    }

    const std::string& existingMergeGuid = existing["mergeGuid"].asString();
    const std::string& incomingMergeGuid = incoming["mergeGuid"].asString();
    if (existingMergeGuid.empty() || existingMergeGuid != incomingMergeGuid)
    {
        return false;
    }

    return existing["type"].asString() == incoming["type"].asString();
}

#ifdef ISTESTPROJECT
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("FrameCommandQueue/EnqueueAndProcessExecutesInOrder")
{
    GatedDatabase     gatedDatabase;
    FrameCommandQueue queue;

    CHECK(queue.isEmpty());
    queue.enqueue({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                            "Cube_1" }
    });
    queue.enqueue({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                            "Cube_2" }
    });
    CHECK(queue.getPendingCount() == 2u);

    size_t executed = queue.process(gatedDatabase);
    CHECK(executed == 2u);
    CHECK(queue.isEmpty());

    std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
    CHECK(view->getProject().getAssetCount() == 2u);
}

TEST_CASE("FrameCommandQueue/MergesConsecutiveCommandsWithSameMergeGuid")
{
    GatedDatabase     gatedDatabase;
    FrameCommandQueue queue;
    std::string       mergeGuid = CADacomb::GUID::random().toString();

    std::string numGuid = CADacomb::GUID::random().toString();
    REQUIRE_NOTHROW(gatedDatabase.execute({
      {      "type", "CreateConstantNumber" },
      {   "version",                      1 },
      { "assetGuid",                numGuid },
      {      "name",              "SliderX" },
      {     "value",                    1.0 }
    }));

    queue.enqueue({
      {      "type", "UpdateConstantNumber" },
      {   "version",                      1 },
      { "assetGuid",                numGuid },
      {     "value",                    2.0 },
      { "mergeGuid",              mergeGuid }
    });
    queue.enqueue({
      {      "type", "UpdateConstantNumber" },
      {   "version",                      1 },
      { "assetGuid",                numGuid },
      {     "value",                    5.0 },
      { "mergeGuid",              mergeGuid }
    });

    CHECK(queue.getPendingCount() == 1u);
    size_t executed = queue.process(gatedDatabase);
    CHECK(executed == 1u);

    std::unique_ptr<ProjectReadView> view   = gatedDatabase.getReadView();
    const auto*                      numPtr = dynamic_cast<const ConstantNumberAsset*>(view->tryGetAsset(CADacomb::GUID(numGuid)));
    REQUIRE(numPtr != nullptr);
    CHECK(numPtr->getValue() == 5.0);
}

TEST_CASE("FrameCommandQueue/DoesNotMergeDifferentMergeGuidsOrTypes")
{
    FrameCommandQueue queue;
    std::string       mergeA = CADacomb::GUID::random().toString();
    std::string       mergeB = CADacomb::GUID::random().toString();

    queue.enqueue({
      {      "type", "UpdateConstantNumber" },
      {   "version",                      1 },
      { "mergeGuid",                 mergeA }
    });
    queue.enqueue({
      {      "type", "UpdateConstantNumber" },
      {   "version",                      1 },
      { "mergeGuid",                 mergeB }
    });
    queue.enqueue({
      {      "type", "UpdateMaterial" },
      {   "version",                1 },
      { "mergeGuid",           mergeB }
    });
    queue.enqueue({
      {      "type", "UpdateMaterial" },
      {   "version",                1 },
      { "mergeGuid",               "" }
    });
    queue.enqueue({
      {      "type", "UpdateMaterial" },
      {   "version",                1 },
      { "mergeGuid",               "" }
    });

    CHECK(queue.getPendingCount() == 5u);
}

#include <atomic>
#include <chrono>
#include <thread>

TEST_CASE("FrameCommandQueue/EnqueueTrackedAndWaitUntilFlushedAcrossThreads")
{
    GatedDatabase     gatedDatabase;
    FrameCommandQueue queue;
    std::atomic<bool> workerDone{ false };
    std::atomic<bool> workerFailed{ false };
    std::string       cubeGuid = CADacomb::GUID::random().toString();

    std::thread worker(
      [&]()
      {
          std::future<void> f = queue.enqueueTracked({
            {      "type", "GenerateCube" },
            {   "version",              1 },
            { "assetGuid",       cubeGuid },
            { "assetName",   "AsyncCube1" }
          });
          queue.waitUntilFlushed();
          try
          {
              f.get();
          }
          catch (const std::exception&)
          {
              workerFailed.store(true);
          }
          workerDone.store(true);
      });

    while (!workerDone.load())
    {
        queue.process(gatedDatabase);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    worker.join();

    CHECK_FALSE(workerFailed.load());

    std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
    CHECK(view->tryGetAsset(CADacomb::GUID(cubeGuid)) != nullptr);
}

TEST_CASE("FrameCommandQueue/AbortWaitersUnblocksWaitingThread")
{
    FrameCommandQueue queue;
    std::future<void> pendingFuture = queue.enqueueTracked({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                       "AbortedCube" }
    });

    std::atomic<bool> caughtAbort{ false };
    std::thread       worker(
      [&]()
      {
          try
          {
              queue.waitUntilFlushed();
          }
          catch (const std::runtime_error&)
          {
              caughtAbort.store(true);
          }
      });

    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    queue.abortWaiters();
    worker.join();

    CHECK(caughtAbort.load());
    CHECK_THROWS_AS(pendingFuture.get(), std::runtime_error);
}

#include "CADaverClient/Execution/LocalSequencer.h"

TEST_CASE("FrameCommandQueue/MergedCommandsEmitSingleSequencedEvent")
{
    GatedDatabase     gatedDatabase;
    LocalSequencer    sequencer(gatedDatabase);
    FrameCommandQueue queue;

    std::string numGuid = CADacomb::GUID::random().toString();
    REQUIRE_NOTHROW(gatedDatabase.execute({
      {      "type", "CreateConstantNumber" },
      {   "version",                      1 },
      { "assetGuid",                numGuid },
      {      "name",         "MergedSlider" },
      {     "value",                    1.0 }
    }));

    std::vector<SequencedCommand> observed;
    sequencer.setCommandObserver([&observed](const SequencedCommand& cmd) { observed.push_back(cmd); });

    const std::string mergeGuid = CADacomb::GUID::random().toString();
    queue.enqueue({
      {      "type", "UpdateConstantNumber" },
      {   "version",                      1 },
      { "assetGuid",                numGuid },
      {     "value",                    2.0 },
      { "mergeGuid",              mergeGuid }
    });
    queue.enqueue({
      {      "type", "UpdateConstantNumber" },
      {   "version",                      1 },
      { "assetGuid",                numGuid },
      {     "value",                    5.0 },
      { "mergeGuid",              mergeGuid }
    });
    queue.enqueue({
      {      "type", "UpdateConstantNumber" },
      {   "version",                      1 },
      { "assetGuid",                numGuid },
      {     "value",                    9.0 },
      { "mergeGuid",              mergeGuid }
    });

    REQUIRE(queue.getPendingCount() == 1u);
    CHECK(queue.process(sequencer) == 1u);
    REQUIRE(observed.size() == 1u);
    CHECK(observed[0].sequenceNumber == 1u);

    std::unique_ptr<ProjectReadView> view   = gatedDatabase.getReadView();
    const auto*                      numPtr = dynamic_cast<const ConstantNumberAsset*>(view->tryGetAsset(CADacomb::GUID(numGuid)));
    REQUIRE(numPtr != nullptr);
    CHECK(numPtr->getValue() == 9.0);
}
#endif
