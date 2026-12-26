#include "Workspace/Time/StepTimeCommand.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Core/Database/Asset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Physics/SoftBody/SoftBodyResource.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

StepTimeCommand::StepTimeCommand() {}

StepTimeCommand::~StepTimeCommand() {}

std::string StepTimeCommand::getType() const
{
    return "StepTime";
}

int StepTimeCommand::getVersion() const
{
    return 1;
}

std::string StepTimeCommand::getDescription() const
{
    return "Command: StepTime\n"
           "Version: 1\n"
           "Purpose: Advances the project time by a given time delta, stepping all time-dependent project systems.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"StepTime\",\n"
           "  \"version\": 1,\n"
           "  \"deltaTime\": <double> (optional, default: 0.016666666666666666),\n"
           "  \"mergeGuid\": <string> (optional)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"StepTime\",\n"
           "  \"version\": 1,\n"
           "  \"deltaTime\": <double>,\n"
           "  \"currentTime\": <double>\n"
           "}";
}

void StepTimeCommand::setInput(const Polyglot::Node& node)
{
    deltaTime = node["deltaTime"].asDouble();
    setMergeGuid(CADacomb::GUID(node["mergeGuid"].asString()));
}

Polyglot::Node StepTimeCommand::execute(Database& database)
{
    if (deltaTime <= 0.0)
    {
        return createErrorResponse("InvalidDeltaTime", "deltaTime must be positive");
    }

    previousTime = database.getCurrentTime();
    currentTime  = previousTime + deltaTime;

    previousTransformations.clear();
    currentTransformations.clear();
    previousVertices.clear();
    currentVertices.clear();

    for (const auto& asset : database.getProject().getAssets())
    {
        glm::dmat4 localTransform(1.0);
        if (getAssetLocalTransformation(database.getProject(), asset->getId(), localTransform))
        {
            previousTransformations[asset->getId()] = localTransform;
        }
        if (hasLinkedSoftBody(database.getProject(), asset->getId()))
        {
            if (auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset))
            {
                previousVertices[asset->getId()] = triAsset->getTriangulation().vertices;
            }
        }
    }

    database.setCurrentTime(currentTime);
    database.getPhysicsSimulation().step(database.getProject(), deltaTime, getMergeGuid());

    for (const auto& asset : database.getProject().getAssets())
    {
        glm::dmat4 localTransform(1.0);
        if (getAssetLocalTransformation(database.getProject(), asset->getId(), localTransform))
        {
            currentTransformations[asset->getId()] = localTransform;
        }
        if (hasLinkedSoftBody(database.getProject(), asset->getId()))
        {
            if (auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset))
            {
                currentVertices[asset->getId()] = triAsset->getTriangulation().vertices;
            }
        }
    }

    return createResponse({
      {   "deltaTime",   deltaTime },
      { "currentTime", currentTime }
    });
}

bool StepTimeCommand::isUndoable() const
{
    return true;
}

void StepTimeCommand::undo(Database& database)
{
    database.setCurrentTime(previousTime);
    database.getPhysicsSimulation().reset();
    for (const auto& pair : previousTransformations)
    {
        database.getProject().setAssetTransformation(pair.first, pair.second);
    }
    for (const auto& pair : previousVertices)
    {
        auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(database.getProject().getAsset(pair.first));
        if (triAsset)
        {
            triAsset->getTriangulation().vertices = pair.second;
            triAsset->markModified();
        }
    }
}

void StepTimeCommand::redo(Database& database)
{
    database.setCurrentTime(currentTime);
    database.getPhysicsSimulation().reset();
    for (const auto& pair : currentTransformations)
    {
        database.getProject().setAssetTransformation(pair.first, pair.second);
    }
    for (const auto& pair : currentVertices)
    {
        auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(database.getProject().getAsset(pair.first));
        if (triAsset)
        {
            triAsset->getTriangulation().vertices = pair.second;
            triAsset->markModified();
        }
    }
}

size_t StepTimeCommand::getUndoSize() const
{
    size_t totalBytes = sizeof(StepTimeCommand) + (previousTransformations.size() + currentTransformations.size()) * (sizeof(CADacomb::GUID) + sizeof(glm::dmat4));
    for (const auto& pair : previousVertices)
    {
        totalBytes += sizeof(CADacomb::GUID) + pair.second.size() * sizeof(glm::dvec3);
    }
    for (const auto& pair : currentVertices)
    {
        totalBytes += sizeof(CADacomb::GUID) + pair.second.size() * sizeof(glm::dvec3);
    }
    return totalBytes;
}

bool StepTimeCommand::isMergeable() const
{
    return true;
}

bool StepTimeCommand::merge(const Command& other)
{
    const auto* otherStep = dynamic_cast<const StepTimeCommand*>(&other);
    if (!otherStep)
    {
        return false;
    }

    deltaTime += otherStep->deltaTime;
    currentTime = otherStep->currentTime;
    for (const auto& pair : otherStep->currentTransformations)
    {
        currentTransformations[pair.first] = pair.second;
    }
    for (const auto& pair : otherStep->currentVertices)
    {
        currentVertices[pair.first] = pair.second;
    }
    return true;
}

double StepTimeCommand::getDeltaTime() const
{
    return deltaTime;
}

bool StepTimeCommand::getAssetLocalTransformation(const Project& project, const CADacomb::GUID& assetId, glm::dmat4& localTransformOut) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return false;
    }
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttachment = graph->getParentAttachment(assetId).lock();
    if (!parentAttachment)
    {
        return false;
    }
    localTransformOut = parentAttachment->getLocalOffset();
    return true;
}

bool StepTimeCommand::hasLinkedSoftBody(const Project& project, const CADacomb::GUID& assetId) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(assetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == assetId)
        {
            if (std::dynamic_pointer_cast<const SoftBodyResource>(project.getAsset(conn->getChildNodeId())))
            {
                return true;
            }
        }
    }
    return false;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "Physics/RigidBody/CreateRigidBodyCommand.h"
#include "Physics/SoftBody/CreateSoftBodyCommand.h"
#include "Physics/Joint/Commands/CreateJointCommand.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Physics/Joint/JointAsset.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"
#include "Physics/RigidBody/RigidBodyAsset.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/UndoStack.h"
#include "Core/Utility/MatrixJson.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("StepTimeCommand/MergedInteractiveRunMatchesSingleHeadlessCommand")
{
    auto setupScene = [](GatedDatabase& db, std::string& floorGuidOut, std::string& cubeGuidOut)
    {
        std::string shapeGuid = db.execute({
                                    {        "type", "CreateCollisionShape" },
                                    {     "version",                      1 },
                                    {        "name",        "ColliderShape" },
                                    {    "friction",                    0.2 },
                                    { "restitution",                    0.0 }
                                  })["asset"]
                                  .asString();

        auto attachWithRigidBody = [&](const std::string& geomGuid, const std::string& rbName, bool isStatic, const glm::dmat4& worldTf) -> std::string
        {
            std::string rbGuid = db.execute({
                                   {     "type", "CreateRigidBody" },
                                   {  "version",                 1 },
                                   {     "name",            rbName },
                                   { "isStatic",          isStatic }
                                 })["asset"]
                                   .asString();

            nlohmann::json rbConns = db.execute({
                                                  {    "type", "GetNodeConnections" },
                                                  { "version",                    1 },
                                                  {    "node",               rbGuid }
                                                })
                                       .toJson();
            db.execute({
              {        "type",                               "UpdateConnectionLocalOffset" },
              {     "version",                                                           1 },
              {  "connection", rbConns.at("connections")[0].at("Id").get<std::string>() },
              { "localOffset",                                  MatrixJson::toJson(worldTf) }
            });

            nlohmann::json rbPorts = db.execute({
                                                  {    "type", "GetNodePorts" },
                                                  { "version",              1 },
                                                  {    "node",         rbGuid }
                                                })
                                       .toJson();
            std::string childrenPortId = rbPorts.at("ports")[1].at("Id").get<std::string>();

            nlohmann::json geomConns = db.execute({
                                                    {    "type", "GetNodeConnections" },
                                                    { "version",                    1 },
                                                    {    "node",             geomGuid }
                                                  })
                                         .toJson();
            db.execute({
              {       "type",                                  "DisconnectPortConnection" },
              {    "version",                                                           1 },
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
                      {    "type",            "ConnectNodeToPort" },
                      { "version",                              1 },
                      {    "port", p.at("Id").get<std::string>() },
                      {    "node",                      shapeGuid },
                      {    "mode",                         "Link" }
                    });
                    break;
                }
            }
            return rbGuid;
        };

        Polyglot::Node floorRes = db.execute({
          {      "type", "GenerateBox" },
          {   "version",             1 },
          { "assetName",       "floor" },
          {     "width",          20.0 },
          {     "depth",          20.0 },
          {    "height",           1.0 }
        });
        floorGuidOut = attachWithRigidBody(floorRes["assetGuid"].asString(), "FloorRB", true, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, -1.0, 0.0)));

        Polyglot::Node cubeRes = db.execute({
          {      "type", "GenerateCube" },
          {   "version",              1 },
          { "assetName",         "cube" }
        });
        cubeGuidOut = attachWithRigidBody(cubeRes["assetGuid"].asString(), "CubeRB", false, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));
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

TEST_CASE("StepTimeCommand/CadAssetRigidBodySimulation")
{
    Database db;
    auto     graph    = db.getProject().getSceneGraph().lock();
    auto     shapeRes = std::make_shared<CollisionShapeResource>();
    db.getProject().addAsset(shapeRes);

    auto wrapRigidBody = [&](const std::shared_ptr<Asset>& geomAsset, bool isStatic, const glm::dmat4& worldTf) -> std::shared_ptr<RigidBodyAsset>
    {
        auto rb = std::make_shared<RigidBodyAsset>(isStatic);
        db.getProject().addAsset(rb);
        db.getProject().setAssetTransformation(rb->getId(), worldTf);
        REQUIRE(db.getProject().linkResource(geomAsset->getId(), shapeRes->getId(), "CollisionShape"));
        graph->disconnect(graph->getParentAttachment(geomAsset->getId()).lock()->getId());
        CADacomb::SceneGraph::PortConnection attach;
        attach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
        attach.setParentNodeId(rb->getId());
        attach.setParentPortId(rb->getPorts()[1]->getId());
        attach.setChildNodeId(geomAsset->getId());
        attach.setChildPortId(geomAsset->getPorts()[0]->getId());
        REQUIRE(graph->connect(attach));
        return rb;
    };

    CADacomb::CAD::KernelSm kernel;
    auto                    floorSolid = kernel.getShapeBuilder().createBox(glm::dvec3(-10.0, -0.5, -10.0), glm::dvec3(20.0, 1.0, 20.0));
    auto                    floorAsset = std::make_shared<CadAsset>();
    floorAsset->setName("CadFloor");
    floorAsset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(floorSolid)));
    db.getProject().addAsset(floorAsset);
    wrapRigidBody(floorAsset, true, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, -1.0, 0.0)));

    auto boxSolid = kernel.getShapeBuilder().createBox(glm::dvec3(-0.5, -0.5, -0.5), glm::dvec3(1.0, 1.0, 1.0));
    auto boxAsset = std::make_shared<CadAsset>();
    boxAsset->setName("CadBox");
    boxAsset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(boxSolid)));
    db.getProject().addAsset(boxAsset);
    wrapRigidBody(boxAsset, false, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 3.0, 0.0)));

    StepTimeCommand stepCmd;
    stepCmd.setInput({
      {      "type", "StepTime" },
      {   "version",          1 },
      { "deltaTime",        0.5 },
      { "mergeGuid",         "" }
    });
    nlohmann::json res = stepCmd.execute(db).toJson();
    CHECK(res.at("type").get<std::string>() == "StepTime");
    CHECK(res.at("currentTime").get<double>() == Catch::Approx(0.5));
    CHECK(boxAsset->getWorldTransform()[3].y < 3.0);
    CHECK(floorAsset->getWorldTransform()[3].y == -1.0);
}

TEST_CASE("StepTimeCommand/VoxelAssetSVORigidBodyAndDynamicChange")
{
    Database db;
    auto     graph    = db.getProject().getSceneGraph().lock();
    auto     shapeRes = std::make_shared<CollisionShapeResource>();
    db.getProject().addAsset(shapeRes);

    auto wrapRigidBody = [&](const std::shared_ptr<Asset>& geomAsset, bool isStatic, const glm::dmat4& worldTf) -> std::shared_ptr<RigidBodyAsset>
    {
        auto rb = std::make_shared<RigidBodyAsset>(isStatic);
        db.getProject().addAsset(rb);
        db.getProject().setAssetTransformation(rb->getId(), worldTf);
        REQUIRE(db.getProject().linkResource(geomAsset->getId(), shapeRes->getId(), "CollisionShape"));
        graph->disconnect(graph->getParentAttachment(geomAsset->getId()).lock()->getId());
        CADacomb::SceneGraph::PortConnection attach;
        attach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
        attach.setParentNodeId(rb->getId());
        attach.setParentPortId(rb->getPorts()[1]->getId());
        attach.setChildNodeId(geomAsset->getId());
        attach.setChildPortId(geomAsset->getPorts()[0]->getId());
        REQUIRE(graph->connect(attach));
        return rb;
    };

    auto floorSvo = std::make_unique<CADacomb::SVO<bool>>(16, false);
    for (int x = 0; x < 16; x++)
    {
        for (int z = 0; z < 16; z++)
        {
            floorSvo->setVoxel(glm::ivec3(x, 7, z), true);
        }
    }
    auto floorAsset = std::make_shared<VoxelAsset1Bit>();
    floorAsset->setName("VoxelFloor");
    floorAsset->setSVO(std::move(floorSvo));
    floorAsset->setAABB(CADacomb::AABB3(glm::dvec3(-8.0, -8.0, -8.0), glm::dvec3(8.0, 8.0, 8.0)));
    db.getProject().addAsset(floorAsset);
    wrapRigidBody(floorAsset, true, glm::dmat4(1.0));

    auto blockSvo   = std::make_unique<CADacomb::SVO<bool>>(4, true);
    auto blockAsset = std::make_shared<VoxelAsset1Bit>();
    blockAsset->setName("VoxelBlock");
    blockAsset->setSVO(std::move(blockSvo));
    blockAsset->setAABB(CADacomb::AABB3(glm::dvec3(-0.5, -0.5, -0.5), glm::dvec3(0.5, 0.5, 0.5)));
    db.getProject().addAsset(blockAsset);
    wrapRigidBody(blockAsset, false, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 2.0, 0.0)));

    CADacomb::GUID sessionGuid = CADacomb::GUID::random();

    StepTimeCommand step1;
    step1.setInput({
      {      "type",             "StepTime" },
      {   "version",                      1 },
      { "deltaTime",                    1.0 },
      { "mergeGuid", sessionGuid.toString() }
    });
    step1.execute(db);

    double restingY = blockAsset->getWorldTransform()[3].y;
    CHECK(restingY < 1.5);
    CHECK(restingY > -0.2);

    for (int x = 0; x < 16; x++)
    {
        for (int z = 0; z < 16; z++)
        {
            floorAsset->getSVO().setVoxel(glm::ivec3(x, 7, z), false);
        }
    }
    floorAsset->setAABB(floorAsset->getAABB());

    StepTimeCommand step2;
    step2.setInput({
      {      "type",             "StepTime" },
      {   "version",                      1 },
      { "deltaTime",                    1.0 },
      { "mergeGuid", sessionGuid.toString() }
    });
    step2.execute(db);

    CHECK(blockAsset->getWorldTransform()[3].y < -2.0);
}

TEST_CASE("StepTimeCommand/SteppedMultiLeafSVOTerrainCollision")
{
    Database db;
    auto     graph    = db.getProject().getSceneGraph().lock();
    auto     shapeRes = std::make_shared<CollisionShapeResource>();
    db.getProject().addAsset(shapeRes);

    auto wrapRigidBody = [&](const std::shared_ptr<Asset>& geomAsset, bool isStatic, const glm::dmat4& worldTf) -> std::shared_ptr<RigidBodyAsset>
    {
        auto rb = std::make_shared<RigidBodyAsset>(isStatic);
        db.getProject().addAsset(rb);
        db.getProject().setAssetTransformation(rb->getId(), worldTf);
        REQUIRE(db.getProject().linkResource(geomAsset->getId(), shapeRes->getId(), "CollisionShape"));
        graph->disconnect(graph->getParentAttachment(geomAsset->getId()).lock()->getId());
        CADacomb::SceneGraph::PortConnection attach;
        attach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
        attach.setParentNodeId(rb->getId());
        attach.setParentPortId(rb->getPorts()[1]->getId());
        attach.setChildNodeId(geomAsset->getId());
        attach.setChildPortId(geomAsset->getPorts()[0]->getId());
        REQUIRE(graph->connect(attach));
        return rb;
    };

    auto terrainSvo = std::make_unique<CADacomb::SVO<bool>>(32, false);
    for (int x = 0; x < 32; x++)
    {
        for (int z = 0; z < 32; z++)
        {
            int maxH = 8 + ((x + z) % 5);
            for (int y = 0; y <= maxH; y++)
            {
                terrainSvo->setVoxel(glm::ivec3(x, y, z), true);
            }
        }
    }
    auto terrainAsset = std::make_shared<VoxelAsset1Bit>();
    terrainAsset->setName("SteppedTerrain");
    terrainAsset->setSVO(std::move(terrainSvo));
    terrainAsset->setAABB(CADacomb::AABB3(glm::dvec3(-16.0, -16.0, -16.0), glm::dvec3(16.0, 16.0, 16.0)));
    db.getProject().addAsset(terrainAsset);
    wrapRigidBody(terrainAsset, true, glm::dmat4(1.0));

    auto fallingSvo = std::make_unique<CADacomb::SVO<bool>>(8, false);
    for (int x = 1; x < 7; x++)
    {
        for (int y = 1; y < 7; y++)
        {
            for (int z = 1; z < 7; z++)
            {
                if ((x + y + z) % 2 == 0)
                {
                    fallingSvo->setVoxel(glm::ivec3(x, y, z), true);
                }
            }
        }
    }
    auto fallingAsset = std::make_shared<VoxelAsset1Bit>();
    fallingAsset->setName("MultiLeafFalling");
    fallingAsset->setSVO(std::move(fallingSvo));
    fallingAsset->setAABB(CADacomb::AABB3(glm::dvec3(-2.0, -2.0, -2.0), glm::dvec3(2.0, 2.0, 2.0)));
    db.getProject().addAsset(fallingAsset);
    wrapRigidBody(fallingAsset, false, glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 2.0, 0.0)));

    StepTimeCommand stepCmd;
    stepCmd.setInput({
      {      "type", "StepTime" },
      {   "version",          1 },
      { "deltaTime",        1.0 },
      { "mergeGuid",         "" }
    });
    nlohmann::json res = stepCmd.execute(db).toJson();
    CHECK(res.at("type").get<std::string>() == "StepTime");
    CHECK(fallingAsset->getWorldTransform()[3].y < 2.0);
    CHECK(fallingAsset->getWorldTransform()[3].y > -6.0);
}

TEST_CASE("StepTimeCommand/SoftBodyDeformationUndoRedoAndMerge")
{
    Database db;
    auto     graph    = db.getProject().getSceneGraph().lock();
    auto     shapeRes = std::make_shared<CollisionShapeResource>();
    db.getProject().addAsset(shapeRes);

    auto floorBody = std::make_shared<RigidBodyAsset>(true);
    db.getProject().addAsset(floorBody);
    db.getProject().setAssetTransformation(floorBody->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(-10.0, -1.0, -10.0)));

    auto floorAsset = std::make_shared<TriangulationAsset>();
    floorAsset->setName("Floor");
    floorAsset->setTriangulation(std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::box(20.0f, 1.0f, 20.0f)));
    db.getProject().addAsset(floorAsset);
    REQUIRE(db.getProject().linkResource(floorAsset->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(floorAsset->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection floorAttach;
    floorAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    floorAttach.setParentNodeId(floorBody->getId());
    floorAttach.setParentPortId(floorBody->getPorts()[1]->getId());
    floorAttach.setChildNodeId(floorAsset->getId());
    floorAttach.setChildPortId(floorAsset->getPorts()[0]->getId());
    REQUIRE(graph->connect(floorAttach));

    auto       softAsset = std::make_shared<TriangulationAsset>();
    glm::dmat4 initialTf = glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 1.8, 0.0));
    softAsset->setName("SoftSphere");
    softAsset->setTriangulation(std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::sphere(12, 12, 1.0f)));
    db.getProject().addAsset(softAsset);
    db.getProject().setAssetTransformation(softAsset->getId(), initialTf);
    CreateSoftBodyCommand softSbCmd;
    softSbCmd.setInput({
      {               "name",                      "SoftSB" },
      {               "mode",                  "Volumetric" },
      {               "mass",                           1.0 },
      {           "pressure",                           0.0 },
      {     "edgeCompliance",                        0.0001 },
      {     "bendCompliance",                         0.001 },
      {   "volumeCompliance",                        0.0002 },
      { "internalResolution",                             4 },
      {            "damping",                          0.25 },
      {           "friction",                           0.4 },
      {        "restitution",                           0.0 },
      {   "solverIterations",                            12 },
      {             "target", softAsset->getId().toString() }
    });
    softSbCmd.execute(db);

    std::vector<glm::dvec3> initialVertices = softAsset->getTriangulation().vertices;
    CADacomb::GUID          playGuid        = CADacomb::GUID::random();

    StepTimeCommand mergedStep;
    for (int i = 0; i < 30; i++)
    {
        StepTimeCommand stepCmd;
        stepCmd.setInput({
          {      "type",          "StepTime" },
          {   "version",                   1 },
          { "deltaTime",          1.0 / 60.0 },
          { "mergeGuid", playGuid.toString() }
        });
        stepCmd.execute(db);
        if (i == 0)
        {
            mergedStep = stepCmd;
        }
        else
        {
            REQUIRE(mergedStep.merge(stepCmd));
        }
    }

    glm::dmat4              deformedTf       = softAsset->getWorldTransform();
    std::vector<glm::dvec3> deformedVertices = softAsset->getTriangulation().vertices;
    CHECK(deformedTf[3].y < 1.8);
    CHECK(deformedVertices != initialVertices);
    CHECK(db.getCurrentTime() == Catch::Approx(0.5));

    mergedStep.undo(db);
    CHECK(softAsset->getWorldTransform() == initialTf);
    CHECK(softAsset->getTriangulation().vertices == initialVertices);
    CHECK(db.getCurrentTime() == Catch::Approx(0.0));

    mergedStep.redo(db);
    CHECK(softAsset->getWorldTransform() == deformedTf);
    CHECK(softAsset->getTriangulation().vertices == deformedVertices);
    CHECK(db.getCurrentTime() == Catch::Approx(0.5));
}

TEST_CASE("StepTimeCommand/AttachedJointChainUndoRedoPreservesTransforms")
{
    Database db;
    auto     graph    = db.getProject().getSceneGraph().lock();
    auto     shapeRes = std::make_shared<CollisionShapeResource>();
    db.getProject().addAsset(shapeRes);

    auto anchorBody = std::make_shared<RigidBodyAsset>(true);
    db.getProject().addAsset(anchorBody);
    glm::dmat4 anchorWorldInitial = glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 4.0, -1.0));
    REQUIRE(db.getProject().setAssetTransformation(anchorBody->getId(), anchorWorldInitial));

    auto anchor = std::make_shared<TriangulationAsset>();
    anchor->setName("Anchor");
    anchor->setTriangulation(std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::box(1.0f, 1.0f, 1.0f)));
    db.getProject().addAsset(anchor);
    REQUIRE(db.getProject().linkResource(anchor->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(anchor->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection anchorAttach;
    anchorAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    anchorAttach.setParentNodeId(anchorBody->getId());
    anchorAttach.setParentPortId(anchorBody->getPorts()[1]->getId());
    anchorAttach.setChildNodeId(anchor->getId());
    anchorAttach.setChildPortId(anchor->getPorts()[0]->getId());
    REQUIRE(graph->connect(anchorAttach));

    CreateJointCommand jointCmd;
    jointCmd.setInput({
      {      "name",                   "HingeJoint" },
      {    "preset",                        "Hinge" },
      { "swingType",                         "Cone" },
      {    "parent", anchorBody->getId().toString() }
    });
    nlohmann::json              jointRes   = jointCmd.execute(db).toJson();
    CADacomb::GUID              jointGuid  = CADacomb::GUID(jointRes.at("asset").get<std::string>());
    std::shared_ptr<JointAsset> jointAsset = std::dynamic_pointer_cast<JointAsset>(db.getProject().getAsset(jointGuid));
    REQUIRE(jointAsset != nullptr);
    glm::dmat4 jointLocalInitial = glm::translate(glm::dmat4(1.0), glm::dvec3(0.5, -0.5, 0.0));
    REQUIRE(db.getProject().setAssetTransformation(jointAsset->getId(), jointLocalInitial));

    auto armBody = std::make_shared<RigidBodyAsset>(false);
    db.getProject().addAsset(armBody);
    graph->disconnect(graph->getParentAttachment(armBody->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection jointToArm;
    jointToArm.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    jointToArm.setParentNodeId(jointAsset->getId());
    jointToArm.setParentPortId(jointAsset->getPorts()[1]->getId());
    glm::dmat4 armLocalInitial = glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 0.0, 0.0));
    jointToArm.setLocalOffset(armLocalInitial);
    jointToArm.setChildNodeId(armBody->getId());
    jointToArm.setChildPortId(armBody->getPorts()[0]->getId());
    REQUIRE(graph->connect(jointToArm));

    auto arm = std::make_shared<TriangulationAsset>();
    arm->setName("Arm");
    arm->setTriangulation(std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::box(1.0f, 1.0f, 1.0f)));
    db.getProject().addAsset(arm);
    REQUIRE(db.getProject().linkResource(arm->getId(), shapeRes->getId(), "CollisionShape"));
    graph->disconnect(graph->getParentAttachment(arm->getId()).lock()->getId());
    CADacomb::SceneGraph::PortConnection armAttach;
    armAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    armAttach.setParentNodeId(armBody->getId());
    armAttach.setParentPortId(armBody->getPorts()[1]->getId());
    armAttach.setChildNodeId(arm->getId());
    armAttach.setChildPortId(arm->getPorts()[0]->getId());
    REQUIRE(graph->connect(armAttach));

    glm::dmat4 jointWorldInitial = jointAsset->getWorldTransform();
    glm::dmat4 armWorldInitial   = arm->getWorldTransform();
    CHECK(jointWorldInitial == anchorWorldInitial * jointLocalInitial);
    CHECK(armWorldInitial == jointWorldInitial * armLocalInitial);

    CADacomb::GUID  playGuid = CADacomb::GUID::random();
    StepTimeCommand mergedStep;
    for (int i = 0; i < 30; i++)
    {
        StepTimeCommand stepCmd;
        stepCmd.setInput({
          {      "type",          "StepTime" },
          {   "version",                   1 },
          { "deltaTime",          1.0 / 60.0 },
          { "mergeGuid", playGuid.toString() }
        });
        stepCmd.execute(db);
        if (i == 0)
        {
            mergedStep = stepCmd;
        }
        else
        {
            REQUIRE(mergedStep.merge(stepCmd));
        }
    }

    glm::dmat4 jointWorldAfterStep = jointAsset->getWorldTransform();
    glm::dmat4 armWorldAfterStep   = arm->getWorldTransform();
    CHECK(jointWorldAfterStep == jointWorldInitial);
    CHECK(armWorldAfterStep[3].y < armWorldInitial[3].y);

    mergedStep.undo(db);
    CHECK(anchor->getWorldTransform() == anchorWorldInitial);
    CHECK(jointAsset->getWorldTransform() == jointWorldInitial);
    CHECK(arm->getWorldTransform() == armWorldInitial);

    mergedStep.redo(db);
    CHECK(anchor->getWorldTransform() == anchorWorldInitial);
    CHECK(jointAsset->getWorldTransform() == jointWorldAfterStep);
    CHECK(arm->getWorldTransform() == armWorldAfterStep);
}
#endif
