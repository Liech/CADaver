#include "CADaverClient/Execution/LocalSequencer.h"

#include "Core/Execution/GatedDatabase.h"

#include <algorithm>
#include <string>

LocalSequencer::LocalSequencer(GatedDatabase& gatedDatabaseInput)
  : gatedDatabase(gatedDatabaseInput)
  , localClientId(CADacomb::GUID::random())
  , seedGenerator(CADacomb::Random::current().nextUint64())
{
}

LocalSequencer::LocalSequencer(GatedDatabase& gatedDatabaseInput, const CADacomb::GUID& clientId, uint64_t initialSeed)
  : gatedDatabase(gatedDatabaseInput)
  , localClientId(clientId)
  , seedGenerator(initialSeed)
{
}

LocalSequencer::~LocalSequencer() {}

const CADacomb::GUID& LocalSequencer::getLocalClientId() const
{
    return localClientId;
}

uint64_t LocalSequencer::getLastSequenceNumber() const
{
    return nextSequenceNumber > 0 ? nextSequenceNumber - 1 : 0;
}

SequencedCommand LocalSequencer::submit(const Polyglot::Node& command)
{
    SequencedCommand sequenced;
    sequenced.sequenceNumber = nextSequenceNumber++;
    sequenced.command        = command;

    if (sequenced.command.isMap())
    {
        if (sequenced.command.contains("commandSeed"))
        {
            sequenced.commandSeed = static_cast<uint64_t>(sequenced.command["commandSeed"].asInt64());
        }
        else
        {
            sequenced.commandSeed            = seedGenerator.nextUint64();
            sequenced.command["commandSeed"] = static_cast<int64_t>(sequenced.commandSeed);
        }

        if (sequenced.command.contains("originClientId") && sequenced.command["originClientId"].isString() && !sequenced.command["originClientId"].asString().empty())
        {
            sequenced.originClientId = CADacomb::GUID(sequenced.command["originClientId"].asString());
        }
        else
        {
            sequenced.originClientId            = localClientId;
            sequenced.command["originClientId"] = localClientId.toString();
        }
    }

    if (commandObserver)
    {
        commandObserver(sequenced);
    }

    return sequenced;
}

void LocalSequencer::submitAndExecute(const Polyglot::Node& command)
{
    SequencedCommand sequenced = submit(command);
    gatedDatabase.execute(sequenced.command);
}

std::future<void> LocalSequencer::executeAsync(const Polyglot::Node& command)
{
    SequencedCommand sequenced = submit(command);
    return gatedDatabase.executeAsync(sequenced.command);
}

void LocalSequencer::wait()
{
    if (waitCallback)
    {
        waitCallback();
    }
}

void LocalSequencer::setWaitCallback(std::function<void()> callback)
{
    waitCallback = std::move(callback);
}

void LocalSequencer::setCommandObserver(std::function<void(const SequencedCommand&)> observer)
{
    commandObserver = std::move(observer);
}

void LocalSequencer::executeSequenced(const SequencedCommand& sequenced)
{
    Polyglot::Node commandNode = sequenced.command;
    if (commandNode.isMap())
    {
        commandNode["commandSeed"] = static_cast<int64_t>(sequenced.commandSeed);
        if (!sequenced.originClientId.isEmpty())
        {
            commandNode["originClientId"] = sequenced.originClientId.toString();
        }
    }

    nextSequenceNumber = std::max(nextSequenceNumber, sequenced.sequenceNumber + 1);

    if (commandObserver)
    {
        commandObserver(sequenced);
    }

    gatedDatabase.execute(commandNode);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Core/Database/Asset.h"
#include "Core/Execution/ProjectReadView.h"
#include <catch2/catch_test_macros.hpp>
#include <vector>

TEST_CASE("LocalSequencer/AssignsMonotonicSequenceAndSeeds")
{
    GatedDatabase  db;
    CADacomb::GUID clientId("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa");
    LocalSequencer sequencer(db, clientId, 42ULL);

    CHECK(sequencer.getLocalClientId() == clientId);
    CHECK(sequencer.getLastSequenceNumber() == 0u);

    SequencedCommand first  = sequencer.submit({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                             "Cube1" }
    });
    SequencedCommand second = sequencer.submit({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                             "Cube2" }
    });

    CHECK(first.sequenceNumber == 1u);
    CHECK(second.sequenceNumber == 2u);
    CHECK(sequencer.getLastSequenceNumber() == 2u);
    CHECK(first.originClientId == clientId);
    CHECK(second.originClientId == clientId);
    CHECK(first.commandSeed != second.commandSeed);
    CHECK(first.command.contains("commandSeed"));
    CHECK(first.command["originClientId"].asString() == clientId.toString());
}

TEST_CASE("LocalSequencer/ObserverAndReplayProduceIdenticalState")
{
    GatedDatabase  dbA;
    GatedDatabase  dbB;
    CADacomb::GUID clientA("11111111-1111-4111-8111-111111111111");
    CADacomb::GUID clientB("22222222-2222-4222-8222-222222222222");
    LocalSequencer seqA(dbA, clientA, 777ULL);
    LocalSequencer seqB(dbB, clientB, 999ULL);

    std::vector<SequencedCommand> stream;
    seqA.setCommandObserver([&stream](const SequencedCommand& cmd) { stream.push_back(cmd); });

    const std::string cubeGuid("33333333-3333-4333-8333-333333333333");
    const std::string dupGuid("44444444-4444-4444-8444-444444444444");

    REQUIRE_NOTHROW(seqA.submitAndExecute({
      {    "type", "ClearProject" },
      { "version",              1 }
    }));
    REQUIRE_NOTHROW(seqA.submitAndExecute({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetGuid",       cubeGuid },
      { "assetName",       "Source" }
    }));
    REQUIRE_NOTHROW(seqA.submitAndExecute({
      {      "type", "DuplicateAsset" },
      {   "version",                1 },
      {     "asset",         cubeGuid },
      { "assetGuid",          dupGuid }
    }));

    REQUIRE(stream.size() == 3u);
    for (const SequencedCommand& cmd : stream)
    {
        REQUIRE_NOTHROW(seqB.executeSequenced(cmd));
    }

    CHECK(seqB.getLastSequenceNumber() == seqA.getLastSequenceNumber());

    std::unique_ptr<ProjectReadView> viewA = dbA.getReadView();
    std::unique_ptr<ProjectReadView> viewB = dbB.getReadView();
    REQUIRE(viewA->getProject().getRootAssetId() == viewB->getProject().getRootAssetId());
    REQUIRE(viewA->getProject().getAssetCount() == viewB->getProject().getAssetCount());

    const Asset* dupA = viewA->tryGetAsset(CADacomb::GUID(dupGuid));
    const Asset* dupB = viewB->tryGetAsset(CADacomb::GUID(dupGuid));
    REQUIRE(dupA != nullptr);
    REQUIRE(dupB != nullptr);
    REQUIRE(dupA->getPorts().size() == dupB->getPorts().size());
    for (size_t i = 0; i < dupA->getPorts().size(); i++)
    {
        CHECK(dupA->getPorts()[i]->getId() == dupB->getPorts()[i]->getId());
    }
}

#include "CADaverClient/Execution/FrameCommandQueue.h"

TEST_CASE("LocalSequencer/WaitDrainsQueuedCommandsViaCallback")
{
    GatedDatabase     db;
    FrameCommandQueue queue;
    LocalSequencer    sequencer(db);
    sequencer.setWaitCallback([&queue, &sequencer]() { queue.process(sequencer); });

    queue.enqueue({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                        "WaitedCube" }
    });
    REQUIRE(queue.getPendingCount() == 1u);

    sequencer.wait();
    CHECK(queue.isEmpty());
    std::unique_ptr<ProjectReadView> view = db.getReadView();
    CHECK(view->getProject().getAssetCount() == 1u);
}

TEST_CASE("LocalSequencer/ExecuteAsyncAssignsSequenceSeedAndOrigin")
{
    GatedDatabase  db;
    CADacomb::GUID clientId("bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb");
    LocalSequencer sequencer(db, clientId, 123ULL);

    std::vector<SequencedCommand> observed;
    sequencer.setCommandObserver([&observed](const SequencedCommand& cmd) { observed.push_back(cmd); });

    CADacomb::GUID cubeGuid = CADacomb::GUID::random();
    auto           future   = sequencer.executeAsync({
      {      "type",      "GenerateCube" },
      {   "version",                   1 },
      { "assetGuid", cubeGuid.toString() },
      { "assetName",         "AsyncCube" }
    });
    REQUIRE_NOTHROW(future.get());

    CHECK(sequencer.getLastSequenceNumber() == 1u);
    REQUIRE(observed.size() == 1u);
    CHECK(observed[0].sequenceNumber == 1u);
    CHECK(observed[0].originClientId == clientId);
    CHECK(observed[0].command.contains("commandSeed"));
    CHECK(observed[0].command["originClientId"].asString() == clientId.toString());

    std::unique_ptr<ProjectReadView> view = db.getReadView();
    CHECK(view->tryGetAsset(cubeGuid) != nullptr);
}
#endif
