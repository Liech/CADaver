#include "CADaverClient/Execution/FrameCommandQueue.h"

#include "CADaverClient/Execution/CommandSequencer.h"
#include "Core/Execution/GatedDatabase.h"

#include <string>

FrameCommandQueue::FrameCommandQueue() {}

FrameCommandQueue::~FrameCommandQueue() {}

void FrameCommandQueue::enqueue(const Polyglot::Node& command)
{
    std::lock_guard<std::mutex> lock(mutex);
    if (!pendingCommands.empty() && canMerge(pendingCommands.back(), command))
    {
        pendingCommands.back() = command;
        return;
    }
    pendingCommands.push_back(command);
}

size_t FrameCommandQueue::process(GatedDatabase& gatedDatabase)
{
    std::vector<Polyglot::Node> toExecute;
    {
        std::lock_guard<std::mutex> lock(mutex);
        toExecute.swap(pendingCommands);
    }

    for (const Polyglot::Node& command : toExecute)
    {
        gatedDatabase.execute(command);
    }

    return toExecute.size();
}

size_t FrameCommandQueue::process(CommandSequencer& sequencer)
{
    std::vector<Polyglot::Node> toExecute;
    {
        std::lock_guard<std::mutex> lock(mutex);
        toExecute.swap(pendingCommands);
    }

    for (const Polyglot::Node& command : toExecute)
    {
        sequencer.submitAndExecute(command);
    }

    return toExecute.size();
}

void FrameCommandQueue::clear()
{
    std::lock_guard<std::mutex> lock(mutex);
    pendingCommands.clear();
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

    Polyglot::Node numRes = gatedDatabase.execute({
      {      "type",              "CreateConstantNumber" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                           "SliderX" },
      {     "value",                                 1.0 }
    });
    REQUIRE(numRes["type"].asString() == "CreateConstantNumber");
    std::string numGuid = numRes["asset"].asString();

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
#endif
