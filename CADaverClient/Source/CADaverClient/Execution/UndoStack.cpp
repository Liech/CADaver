#include "CADaverClient/Execution/UndoStack.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/UndoContainer.h"

UndoStack::UndoStack(GatedDatabase& gatedDatabaseInput)
  : gatedDatabase(gatedDatabaseInput)
{
    gatedDatabase.setUndoCallback([this](std::unique_ptr<UndoContainer> container) { push(std::move(container)); });
}

UndoStack::~UndoStack() {}

void UndoStack::push(std::unique_ptr<UndoContainer> container)
{
    if (!container)
    {
        return;
    }
    redoHistory.clear();
    if (!undoHistory.empty())
    {
        auto& top = undoHistory.back();
        if (top && top->isMergeable() && container->isMergeable() && !isZeroGuid(top->getMergeGuid()) && top->getMergeGuid() == container->getMergeGuid())
        {
            if (top->merge(*container))
            {
                prune();
                return;
            }
        }
    }
    undoHistory.push_back(std::move(container));
    prune();
}

bool UndoStack::canUndo() const
{
    return !undoHistory.empty();
}

bool UndoStack::canRedo() const
{
    return !redoHistory.empty();
}

void UndoStack::undo()
{
    if (undoHistory.empty())
    {
        return;
    }
    if (onUndoCallback)
    {
        onUndoCallback();
    }
    auto container = std::move(undoHistory.back());
    undoHistory.pop_back();
    gatedDatabase.undo(*container);
    redoHistory.push_back(std::move(container));
}

void UndoStack::redo()
{
    if (redoHistory.empty())
    {
        return;
    }
    auto container = std::move(redoHistory.back());
    redoHistory.pop_back();
    gatedDatabase.redo(*container);
    undoHistory.push_back(std::move(container));
}

void UndoStack::clear()
{
    undoHistory.clear();
    redoHistory.clear();
}

size_t UndoStack::getMaxSteps() const
{
    return maxSteps;
}

void UndoStack::setMaxSteps(size_t steps)
{
    maxSteps = steps;
    prune();
}

size_t UndoStack::getMaxMemoryBytes() const
{
    return maxMemoryBytes;
}

void UndoStack::setMaxMemoryBytes(size_t bytes)
{
    maxMemoryBytes = bytes;
    prune();
}

size_t UndoStack::getTotalMemoryBytes() const
{
    size_t total = 0;
    for (const auto& container : undoHistory)
    {
        if (container)
        {
            total += container->getUndoSize();
        }
    }
    for (const auto& container : redoHistory)
    {
        if (container)
        {
            total += container->getUndoSize();
        }
    }
    return total;
}

const std::vector<std::unique_ptr<UndoContainer>>& UndoStack::getUndoHistory() const
{
    return undoHistory;
}

const std::vector<std::unique_ptr<UndoContainer>>& UndoStack::getRedoHistory() const
{
    return redoHistory;
}

void UndoStack::setOnUndoCallback(std::function<void()> callback)
{
    onUndoCallback = std::move(callback);
}

void UndoStack::prune()
{
    while (undoHistory.size() > maxSteps)
    {
        undoHistory.erase(undoHistory.begin());
    }

    while (undoHistory.size() > 1 && getTotalMemoryBytes() > maxMemoryBytes)
    {
        undoHistory.erase(undoHistory.begin());
    }
}

bool UndoStack::isZeroGuid(const CADacomb::GUID& guid) const
{
    return guid.isEmpty();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADaverClient/Execution/LocalSequencer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Core/Utility/MatrixJson.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include <catch2/catch_approx.hpp>

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("UndoStack/InitialState")
{
    GatedDatabase gatedDatabase;
    UndoStack     stack(gatedDatabase);

    REQUIRE_FALSE(stack.canUndo());
    REQUIRE_FALSE(stack.canRedo());
    REQUIRE(stack.getTotalMemoryBytes() == 0);
}

TEST_CASE("UndoStack/MergesTransformCommandsWithSameMergeGuid")
{
    GatedDatabase gatedDatabase;
    UndoStack     stack(gatedDatabase);

    Polyglot::Node genRes    = gatedDatabase.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                              "cube" }
    });
    std::string    assetGuid = genRes["assetGuid"].asString();
    std::string    connectionGuid;
    {
        std::unique_ptr<ProjectReadView>                        view  = gatedDatabase.getReadView();
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = view->getProject().getSceneGraph().lock();
        connectionGuid                                                = graph->getConnections(CADacomb::GUID(assetGuid))[0].lock()->getId().toString();
    }
    stack.clear();

    CADacomb::GUID mergeGuid = CADacomb::GUID::random();
    glm::dmat4     t1        = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 0.0, 0.0));
    glm::dmat4     t2        = glm::translate(glm::dmat4(1.0), glm::dvec3(5.0, 0.0, 0.0));

    gatedDatabase.execute({
      {        "type", "UpdateConnectionLocalOffset" },
      {     "version",                             1 },
      {  "connection",                connectionGuid },
      { "localOffset",        MatrixJson::toJson(t1) },
      {   "mergeGuid",          mergeGuid.toString() }
    });
    gatedDatabase.execute({
      {        "type", "UpdateConnectionLocalOffset" },
      {     "version",                             1 },
      {  "connection",                connectionGuid },
      { "localOffset",        MatrixJson::toJson(t2) },
      {   "mergeGuid",          mergeGuid.toString() }
    });

    REQUIRE(stack.getUndoHistory().size() == 1);

    stack.undo();
    {
        std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
        CHECK(view->tryGetAsset(CADacomb::GUID(assetGuid))->getWorldTransform() == glm::dmat4(1.0));
    }

    stack.redo();
    {
        std::unique_ptr<ProjectReadView> view = gatedDatabase.getReadView();
        CHECK(view->tryGetAsset(CADacomb::GUID(assetGuid))->getWorldTransform() == t2);
    }
}

TEST_CASE("UndoStack/DoesNotMergeWithZeroOrDifferentMergeGuid")
{
    GatedDatabase gatedDatabase;
    UndoStack     stack(gatedDatabase);

    Polyglot::Node genRes    = gatedDatabase.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                              "cube" }
    });
    std::string    assetGuid = genRes["assetGuid"].asString();
    std::string    connectionGuid;
    {
        std::unique_ptr<ProjectReadView>                        view  = gatedDatabase.getReadView();
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = view->getProject().getSceneGraph().lock();
        connectionGuid                                                = graph->getConnections(CADacomb::GUID(assetGuid))[0].lock()->getId().toString();
    }
    stack.clear();

    glm::dmat4 t1 = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 0.0, 0.0));
    glm::dmat4 t2 = glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 0.0, 0.0));
    glm::dmat4 t3 = glm::translate(glm::dmat4(1.0), glm::dvec3(3.0, 0.0, 0.0));

    gatedDatabase.execute({
      {        "type",          "UpdateConnectionLocalOffset" },
      {     "version",                                      1 },
      {  "connection",                         connectionGuid },
      { "localOffset",                 MatrixJson::toJson(t1) },
      {   "mergeGuid", "00000000-0000-0000-0000-000000000000" }
    });
    gatedDatabase.execute({
      {        "type",          "UpdateConnectionLocalOffset" },
      {     "version",                                      1 },
      {  "connection",                         connectionGuid },
      { "localOffset",                 MatrixJson::toJson(t2) },
      {   "mergeGuid", "00000000-0000-0000-0000-000000000000" }
    });
    gatedDatabase.execute({
      {        "type",       "UpdateConnectionLocalOffset" },
      {     "version",                                   1 },
      {  "connection",                      connectionGuid },
      { "localOffset",              MatrixJson::toJson(t3) },
      {   "mergeGuid", CADacomb::GUID::random().toString() }
    });

    CHECK(stack.getUndoHistory().size() == 3);
}

TEST_CASE("UndoStack/OnUndoCallback")
{
    GatedDatabase gatedDatabase;
    UndoStack     stack(gatedDatabase);

    int callbackCount = 0;
    stack.setOnUndoCallback([&callbackCount]() { callbackCount++; });

    stack.undo();
    CHECK(callbackCount == 0);

    gatedDatabase.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                              "cube" }
    });
    stack.undo();
    CHECK(callbackCount == 1);
}

TEST_CASE("UndoStack/MergedStepTimeMatchesSingleHeadlessCommand")
{
    auto setupScene = [](GatedDatabase& db, std::string& floorGuidOut, std::string& cubeGuidOut)
    {
        std::string shapeGuid = db.execute({
          {        "type",              "CreateCollisionShape" },
          {     "version",                                   1 },
          {   "assetGuid", CADacomb::GUID::random().toString() },
          {        "name",                     "ColliderShape" },
          {    "friction",                                 0.2 },
          { "restitution",                                 0.0 }
        })["asset"]
                                  .asString();

        auto attachWithRigidBody = [&](const std::string& geomGuid, const std::string& rbName, bool isStatic, const glm::dmat4& worldTf) -> std::string
        {
            std::string rbGuid = db.execute({
              {      "type",                   "CreateRigidBody" },
              {   "version",                                   1 },
              { "assetGuid", CADacomb::GUID::random().toString() },
              {      "name",                              rbName },
              {  "isStatic",                            isStatic }
            })["asset"]
                                   .asString();

            std::string rbConnId;
            std::string childrenPortId;
            std::string geomConnId;
            std::string collisionPortId;
            {
                std::unique_ptr<ProjectReadView>                        view  = db.getReadView();
                std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = view->getProject().getSceneGraph().lock();
                rbConnId                                                      = graph->getConnections(CADacomb::GUID(rbGuid))[0].lock()->getId().toString();
                childrenPortId                                                = view->tryGetAsset(CADacomb::GUID(rbGuid))->getPorts()[1]->getId().toString();
                geomConnId                                                    = graph->getConnections(CADacomb::GUID(geomGuid))[0].lock()->getId().toString();
                for (const std::shared_ptr<CADacomb::SceneGraph::Port>& p : view->tryGetAsset(CADacomb::GUID(geomGuid))->getPorts())
                {
                    if (p && p->getClassName() == "CollisionShapeTargetPort")
                    {
                        collisionPortId = p->getId().toString();
                        break;
                    }
                }
            }
            db.execute({
              {        "type", "UpdateConnectionLocalOffset" },
              {     "version",                             1 },
              {  "connection",                      rbConnId },
              { "localOffset",   MatrixJson::toJson(worldTf) }
            });
            db.execute({
              {       "type", "DisconnectPortConnection" },
              {    "version",                          1 },
              { "connection",                 geomConnId }
            });
            db.execute({
              {    "type", "ConnectNodeToPort" },
              { "version",                   1 },
              {    "port",      childrenPortId },
              {    "node",            geomGuid },
              {    "mode",            "Attach" }
            });
            if (!collisionPortId.empty())
            {
                db.execute({
                  {    "type", "ConnectNodeToPort" },
                  { "version",                   1 },
                  {    "port",     collisionPortId },
                  {    "node",           shapeGuid },
                  {    "mode",              "Link" }
                });
            }
            return rbGuid;
        };

        Polyglot::Node floorRes = db.execute({
          {      "type",                       "GenerateBox" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          { "assetName",                             "floor" },
          {     "width",                                20.0 },
          {     "depth",                                20.0 },
          {    "height",                                 1.0 }
        });
        floorGuidOut            = attachWithRigidBody(floorRes["assetGuid"].asString(), "FloorRB", true, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, -1.0, 0.0)));

        Polyglot::Node cubeRes = db.execute({
          {      "type",                      "GenerateCube" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          { "assetName",                              "cube" }
        });
        cubeGuidOut            = attachWithRigidBody(cubeRes["assetGuid"].asString(), "CubeRB", false, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));
    };

    GatedDatabase interactiveDb;
    UndoStack     interactiveUndo(interactiveDb);
    std::string   incFloorGuid;
    std::string   incCubeGuid;
    setupScene(interactiveDb, incFloorGuid, incCubeGuid);
    interactiveUndo.clear();

    CADacomb::GUID playGuid = CADacomb::GUID::random();
    const int      steps    = 30;
    const double   dt       = 1.0 / 60.0;
    for (int i = 0; i < steps; i++)
    {
        interactiveDb.execute({
          {      "type",          "StepTime" },
          {   "version",                   1 },
          { "deltaTime",                  dt },
          { "mergeGuid", playGuid.toString() }
        });
    }

    REQUIRE(interactiveUndo.getUndoHistory().size() == 1);

    glm::dmat4 incFinalTransform;
    {
        std::unique_ptr<ProjectReadView> view = interactiveDb.getReadView();
        CHECK(view->getCurrentTime() == Catch::Approx(static_cast<double>(steps) * dt));
        incFinalTransform = view->tryGetAsset(CADacomb::GUID(incCubeGuid))->getWorldTransform();
    }
    CHECK(incFinalTransform[3].y < 3.0);

    GatedDatabase headlessDb;
    std::string   headlessFloorGuid;
    std::string   headlessCubeGuid;
    setupScene(headlessDb, headlessFloorGuid, headlessCubeGuid);

    headlessDb.execute({
      {      "type",                      "StepTime" },
      {   "version",                               1 },
      { "deltaTime", static_cast<double>(steps) * dt },
      { "mergeGuid",                              "" }
    });

    glm::dmat4 headlessFinalTransform;
    {
        std::unique_ptr<ProjectReadView> view = headlessDb.getReadView();
        headlessFinalTransform                = view->tryGetAsset(CADacomb::GUID(headlessCubeGuid))->getWorldTransform();
    }

    CHECK(incFinalTransform == headlessFinalTransform);

    interactiveUndo.undo();
    {
        std::unique_ptr<ProjectReadView> view = interactiveDb.getReadView();
        CHECK(view->getCurrentTime() == Catch::Approx(0.0));
        CHECK(view->tryGetAsset(CADacomb::GUID(incCubeGuid))->getWorldTransform() == glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));
    }

    interactiveUndo.redo();
    {
        std::unique_ptr<ProjectReadView> view = interactiveDb.getReadView();
        CHECK(view->getCurrentTime() == Catch::Approx(static_cast<double>(steps) * dt));
        CHECK(view->tryGetAsset(CADacomb::GUID(incCubeGuid))->getWorldTransform() == incFinalTransform);
    }
}

TEST_CASE("UndoStack/IgnoresRemoteClientCommands")
{
    GatedDatabase  db;
    UndoStack      stack(db);
    CADacomb::GUID localClient("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa");
    CADacomb::GUID remoteClient("bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb");
    db.setLocalClientId(localClient);

    LocalSequencer localSequencer(db, localClient, 100ULL);
    CADacomb::GUID localCubeGuid("11111111-1111-4111-8111-111111111111");
    CADacomb::GUID remoteBoxGuid("22222222-2222-4222-8222-222222222222");

    REQUIRE(localSequencer
              .submitAndExecute({
                {      "type",           "GenerateCube" },
                {   "version",                        1 },
                { "assetGuid", localCubeGuid.toString() },
                { "assetName",              "LocalCube" }
    })["type"]
              .asString() == "GenerateCube");

    REQUIRE(db.execute({
              {           "type",            "GenerateBox" },
              {        "version",                        1 },
              {      "assetGuid", remoteBoxGuid.toString() },
              {      "assetName",              "RemoteBox" },
              {          "width",                      1.0 },
              {          "depth",                      1.0 },
              {         "height",                      1.0 },
              { "originClientId",  remoteClient.toString() }
    })["type"]
              .asString() == "GenerateBox");

    {
        std::unique_ptr<ProjectReadView> view = db.getReadView();
        CHECK(view->tryGetAsset(localCubeGuid) != nullptr);
        CHECK(view->tryGetAsset(remoteBoxGuid) != nullptr);
    }

    CHECK(stack.getUndoHistory().size() == 1u);
    stack.undo();

    std::unique_ptr<ProjectReadView> viewAfterUndo = db.getReadView();
    CHECK(viewAfterUndo->tryGetAsset(localCubeGuid) == nullptr);
    CHECK(viewAfterUndo->tryGetAsset(remoteBoxGuid) != nullptr);
}
#endif
