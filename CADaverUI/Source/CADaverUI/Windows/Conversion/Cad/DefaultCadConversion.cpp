#include "Windows/Conversion/Cad/DefaultCadConversion.h"

#include "CADaverClient/Execution/CommandSequencer.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

#include <chrono>
#include <nlohmann/json.hpp>

DefaultCadConversion::DefaultCadConversion(GatedDatabase& gatedDatabase, CommandSequencer& sequencer, Defer& defer, const CADacomb::GUID& assetGuid)
  : gatedDatabase(&gatedDatabase)
  , sequencer(&sequencer)
  , defer(&defer)
  , assetGuid(assetGuid)
{
}

DefaultCadConversion::~DefaultCadConversion() {}

void DefaultCadConversion::start(GatedDatabase& gatedDatabase, CommandSequencer& sequencer, Defer& defer, const CADacomb::GUID& assetGuid)
{
    std::make_shared<DefaultCadConversion>(gatedDatabase, sequencer, defer, assetGuid)->launch();
}

void DefaultCadConversion::launch()
{
    componentGuid = CADacomb::GUID::random();
    clusterFuture = sequencer->executeAsync({
      {                    "type",        "ClusterByNormal" },
      {                 "version",                        1 },
      {         "resultAssetGuid", componentGuid.toString() },
      {               "assetGuid",     assetGuid.toString() },
      { "neighborThresholdActive",                     true },
      {       "neighborThreshold",                     35.0 },
      {  "overallThresholdActive",                    false },
      {        "overallThreshold",                     45.0 },
      {            "withoutHoles",                    false },
      {                    "name",        "Normal Clusters" }
    });
    schedulePoll();
}

void DefaultCadConversion::schedulePoll()
{
    std::shared_ptr<DefaultCadConversion> self = shared_from_this();
    defer->defer([self]() { self->poll(); });
}

void DefaultCadConversion::poll()
{
    if (clusterFuture.wait_for(std::chrono::seconds(0)) != std::future_status::ready || gatedDatabase->hasActiveTasks())
    {
        schedulePoll();
        return;
    }

    clusterFuture.get();

    sequencer->executeAsync({
      {                      "type",            "ConvertClusteringToCad" },
      {                   "version",                                   1 },
      {           "resultAssetGuid", CADacomb::GUID::random().toString() },
      {                 "assetGuid",                assetGuid.toString() },
      {             "componentGuid",            componentGuid.toString() },
      {        "planarityTolerance",                                1e-3 },
      { "boundarySimplifyTolerance",                                1e-4 },
      {           "stitchTolerance",                                1e-3 },
      {              "tryMakeSolid",                                true }
    });
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/LocalSequencer.h"
#include <catch2/catch_test_macros.hpp>
#include <thread>

TEST_CASE("DefaultCadConversion/ClustersAndConvertsCube")
{
    Defer          deferQueue;
    GatedDatabase  gatedDatabase;
    LocalSequencer sequencer(gatedDatabase);
    gatedDatabase.setDispatchCallback([&deferQueue](std::function<void()> task) { deferQueue.defer(std::move(task)); });

    CADacomb::GUID assetGuid = CADacomb::GUID::random();
    gatedDatabase.execute({
      {      "type",       "GenerateCube" },
      {   "version",                    1 },
      { "assetGuid", assetGuid.toString() },
      { "assetName",               "cube" }
    });

    DefaultCadConversion::start(gatedDatabase, sequencer, deferQueue, assetGuid);

    bool found = false;
    for (int i = 0; i < 2000 && !found; i++)
    {
        deferQueue.process();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

        std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
        for (const std::shared_ptr<const Asset>& asset : view->getProject().getAssets())
        {
            if (asset && asset->getName() == "cube_CAD")
            {
                found = true;
            }
        }
    }
    CHECK(found);
}
#endif
