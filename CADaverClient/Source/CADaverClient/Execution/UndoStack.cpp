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

    Polyglot::Node genRes         = gatedDatabase.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                              "cube" }
    });
    std::string    assetGuid      = genRes["assetGuid"].asString();
    nlohmann::json connsRes       = gatedDatabase
                                      .execute({
                                        {    "type", "GetNodeConnections" },
                                        { "version",                    1 },
                                        {    "node",            assetGuid }
    })
                                      .toJson();
    std::string    connectionGuid = connsRes.at("connections")[0].at("Id").get<std::string>();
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
    Polyglot::Node afterUndo = gatedDatabase.execute({
      {    "type", "GetTransform" },
      { "version",              1 },
      {    "node",      assetGuid }
    });
    CHECK(MatrixJson::fromJson(afterUndo["transform"].toJson()) == glm::dmat4(1.0));

    stack.redo();
    Polyglot::Node afterRedo = gatedDatabase.execute({
      {    "type", "GetTransform" },
      { "version",              1 },
      {    "node",      assetGuid }
    });
    CHECK(MatrixJson::fromJson(afterRedo["transform"].toJson()) == t2);
}

TEST_CASE("UndoStack/DoesNotMergeWithZeroOrDifferentMergeGuid")
{
    GatedDatabase gatedDatabase;
    UndoStack     stack(gatedDatabase);

    Polyglot::Node genRes         = gatedDatabase.execute({
      {      "type",                      "GenerateCube" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() },
      { "assetName",                              "cube" }
    });
    std::string    assetGuid      = genRes["assetGuid"].asString();
    nlohmann::json connsRes       = gatedDatabase
                                      .execute({
                                        {    "type", "GetNodeConnections" },
                                        { "version",                    1 },
                                        {    "node",            assetGuid }
    })
                                      .toJson();
    std::string    connectionGuid = connsRes.at("connections")[0].at("Id").get<std::string>();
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

            nlohmann::json rbConns = db.execute({
                                                  {    "type", "GetNodeConnections" },
                                                  { "version",                    1 },
                                                  {    "node",               rbGuid }
            })
                                       .toJson();
            db.execute({
              {        "type",                            "UpdateConnectionLocalOffset" },
              {     "version",                                                        1 },
              {  "connection", rbConns.at("connections")[0].at("Id").get<std::string>() },
              { "localOffset",                              MatrixJson::toJson(worldTf) }
            });

            nlohmann::json rbPorts        = db.execute({
                                                         {    "type", "GetNodePorts" },
                                                         { "version",              1 },
                                                         {    "node",         rbGuid }
            })
                                              .toJson();
            std::string    childrenPortId = rbPorts.at("ports")[1].at("Id").get<std::string>();

            nlohmann::json geomConns = db.execute({
                                                    {    "type", "GetNodeConnections" },
                                                    { "version",                    1 },
                                                    {    "node",             geomGuid }
            })
                                         .toJson();
            db.execute({
              {       "type",                                 "DisconnectPortConnection" },
              {    "version",                                                          1 },
              { "connection", geomConns.at("connections")[0].at("Id").get<std::string>() }
            });
            db.execute({
              {    "type", "ConnectNodeToPort" },
              { "version",                   1 },
              {    "port",      childrenPortId },
              {    "node",            geomGuid },
              {    "mode",            "Attach" }
            });

            nlohmann::json geomPorts = db.execute({
                                                    {    "type", "GetNodePorts" },
                                                    { "version",              1 },
                                                    {    "node",       geomGuid }
            })
                                         .toJson();
            for (const nlohmann::json& p : geomPorts.at("ports"))
            {
                if (p.at("ClassName").get<std::string>() == "CollisionShapeTargetPort")
                {
                    db.execute({
                      {    "type",           "ConnectNodeToPort" },
                      { "version",                             1 },
                      {    "port", p.at("Id").get<std::string>() },
                      {    "node",                     shapeGuid },
                      {    "mode",                        "Link" }
                    });
                    break;
                }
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

    Polyglot::Node timeAfterSteps = interactiveDb.execute({
      {    "type", "GetCurrentTime" },
      { "version",                1 }
    });
    CHECK(timeAfterSteps["currentTime"].asDouble() == Catch::Approx(static_cast<double>(steps) * dt));

    Polyglot::Node incTransformRes   = interactiveDb.execute({
      {    "type", "GetTransform" },
      { "version",              1 },
      {    "node",    incCubeGuid }
    });
    glm::dmat4     incFinalTransform = MatrixJson::fromJson(incTransformRes["transform"].toJson());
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

    Polyglot::Node headlessTransformRes   = headlessDb.execute({
      {    "type",   "GetTransform" },
      { "version",                1 },
      {    "node", headlessCubeGuid }
    });
    glm::dmat4     headlessFinalTransform = MatrixJson::fromJson(headlessTransformRes["transform"].toJson());

    CHECK(incFinalTransform == headlessFinalTransform);

    interactiveUndo.undo();
    Polyglot::Node timeAfterUndo = interactiveDb.execute({
      {    "type", "GetCurrentTime" },
      { "version",                1 }
    });
    CHECK(timeAfterUndo["currentTime"].asDouble() == Catch::Approx(0.0));

    Polyglot::Node undoneRes = interactiveDb.execute({
      {    "type", "GetTransform" },
      { "version",              1 },
      {    "node",    incCubeGuid }
    });
    CHECK(MatrixJson::fromJson(undoneRes["transform"].toJson()) == glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));

    interactiveUndo.redo();
    Polyglot::Node timeAfterRedo = interactiveDb.execute({
      {    "type", "GetCurrentTime" },
      { "version",                1 }
    });
    CHECK(timeAfterRedo["currentTime"].asDouble() == Catch::Approx(static_cast<double>(steps) * dt));

    Polyglot::Node redoneRes = interactiveDb.execute({
      {    "type", "GetTransform" },
      { "version",              1 },
      {    "node",    incCubeGuid }
    });
    CHECK(MatrixJson::fromJson(redoneRes["transform"].toJson()) == incFinalTransform);
}

#include "CADaverClient/Execution/LocalSequencer.h"
#include "Core/Execution/ProjectReadView.h"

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
