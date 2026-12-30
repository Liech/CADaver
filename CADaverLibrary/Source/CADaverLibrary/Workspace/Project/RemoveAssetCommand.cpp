#include "Workspace/Project/RemoveAssetCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/CadaverAssetFactory.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Database/Database.h"
#include <queue>
#include <set>
#include <stdexcept>

RemoveAssetCommand::RemoveAssetCommand() {}

RemoveAssetCommand::~RemoveAssetCommand() {}

std::string RemoveAssetCommand::getType() const
{
    return "RemoveAsset";
}

int RemoveAssetCommand::getVersion() const
{
    return 1;
}

std::string RemoveAssetCommand::getDescription() const
{
    return "Command: RemoveAsset\n"
           "Version: 1\n"
           "Purpose: Removes an asset and its attached subtree from the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"RemoveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"RemoveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

void RemoveAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
}

void RemoveAssetCommand::execute(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    CADacomb::Scene::AssetRegistry&                   registry = database.getProject().getAssetRegistry();
    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph    = database.getProject().getSceneGraph().lock();

    removedAssetIds                         = { assetGuid };
    std::vector<CADacomb::GUID> descendants = graph->getAssets(assetGuid, false);
    removedAssetIds.insert(removedAssetIds.end(), descendants.begin(), descendants.end());

    std::set<CADacomb::GUID>   removedSet(removedAssetIds.begin(), removedAssetIds.end());
    std::queue<CADacomb::GUID> pendingScan;
    for (const CADacomb::GUID& id : removedAssetIds)
    {
        pendingScan.push(id);
    }

    while (!pendingScan.empty())
    {
        CADacomb::GUID currentId = pendingScan.front();
        pendingScan.pop();

        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(currentId))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link || conn->getParentNodeId() != currentId)
            {
                continue;
            }

            CADacomb::GUID childId = conn->getChildNodeId();
            if (removedSet.count(childId) > 0 || !database.getProject().hasAsset(childId))
            {
                continue;
            }

            if (!graph->getParentAttachment(childId).expired())
            {
                continue;
            }

            bool hasSurvivingLinkParent = false;
            for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakIncoming : graph->getConnections(childId))
            {
                std::shared_ptr<const CADacomb::SceneGraph::PortConnection> incoming = weakIncoming.lock();
                if (incoming && incoming->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && incoming->getChildNodeId() == childId && removedSet.count(incoming->getParentNodeId()) == 0)
                {
                    hasSurvivingLinkParent = true;
                    break;
                }
            }

            if (hasSurvivingLinkParent)
            {
                continue;
            }

            if (removedSet.insert(childId).second)
            {
                removedAssetIds.push_back(childId);
                pendingScan.push(childId);

                for (const CADacomb::GUID& childDescId : graph->getAssets(childId, false))
                {
                    if (removedSet.insert(childDescId).second)
                    {
                        removedAssetIds.push_back(childDescId);
                        pendingScan.push(childDescId);
                    }
                }
            }
        }
    }

    removedAssets.clear();
    undoByteSize = 0;
    for (const CADacomb::GUID& id : removedAssetIds)
    {
        std::shared_ptr<Asset> target = database.getProject().getAsset(id);
        if (target)
        {
            undoByteSize += target->getSizeInBytes();
            removedAssets.push_back(target);
        }
    }

    undoSnapshot = CADacomb::Scene::UndoSnapshot::capture(registry, *graph, {});

    for (const CADacomb::GUID& id : removedAssetIds)
    {
        database.getProject().removeAsset(id);
    }

    return;
}

bool RemoveAssetCommand::isUndoable() const
{
    return !removedAssetIds.empty();
}

void RemoveAssetCommand::undo(Database& database)
{
    if (!removedAssetIds.empty())
    {
        CADacomb::Scene::AssetRegistry&                   registry = database.getProject().getAssetRegistry();
        std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph    = database.getProject().getSceneGraph().lock();
        for (const std::shared_ptr<Asset>& asset : removedAssets)
        {
            asset->setSceneGraph(graph);
            registry.addAsset(asset);
        }

        CadaverAssetFactory::registerAssets();
        CadaverPorts::registerPorts();
        undoSnapshot.restore(registry, graph);
        database.getProject().bindSceneGraphToAssets();
    }
}

void RemoveAssetCommand::redo(Database& database)
{
    for (const CADacomb::GUID& id : removedAssetIds)
    {
        database.getProject().removeAsset(id);
    }
}

size_t RemoveAssetCommand::getUndoSize() const
{
    return sizeof(RemoveAssetCommand) + undoByteSize;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
#include "Resources/Material/MaterialResource.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("RemoveAssetCommand/UndoRestoresWorldTransformAndSubtree")
{
    Database   database;
    auto       parentAsset     = std::make_shared<TriangulationAsset>();
    auto       childAsset      = std::make_shared<TriangulationAsset>();
    glm::dmat4 targetTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(4.0, 5.0, 6.0));
    database.getProject().addAsset(parentAsset);
    database.getProject().addAsset(childAsset);

    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph = database.getProject().getSceneGraph().lock();

    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentRootAttach = graph->getParentAttachment(parentAsset->getId()).lock();
    REQUIRE(graph->updateConnectionLocalOffset(parentRootAttach->getId(), targetTransform));

    auto           parentBasePort   = std::make_unique<CADacomb::SceneGraph::BasePort>();
    CADacomb::GUID parentBasePortId = parentBasePort->getId();
    parentAsset->addPort(std::move(parentBasePort));

    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> childRootAttach = graph->getParentAttachment(childAsset->getId()).lock();
    REQUIRE(graph->disconnect(childRootAttach->getId()));

    CADacomb::SceneGraph::PortConnection attachConn;
    attachConn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    attachConn.setParentNodeId(parentAsset->getId());
    attachConn.setParentPortId(parentBasePortId);
    attachConn.setChildNodeId(childAsset->getId());
    attachConn.setChildPortId(childAsset->getPorts()[0]->getId());
    REQUIRE(graph->connect(attachConn));

    RemoveAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {      "type",                   "RemoveAsset" },
      {   "version",                               1 },
      { "assetGuid", parentAsset->getId().toString() }
    }));
    REQUIRE_NOTHROW(cmd.execute(database));
    CHECK_FALSE(database.getProject().hasAsset(parentAsset->getId()));
    CHECK_FALSE(database.getProject().hasAsset(childAsset->getId()));

    cmd.undo(database);
    REQUIRE(database.getProject().hasAsset(parentAsset->getId()));
    REQUIRE(database.getProject().hasAsset(childAsset->getId()));
    CHECK(database.getProject().getAsset(parentAsset->getId())->getWorldTransform() == targetTransform);

    cmd.redo(database);
    CHECK_FALSE(database.getProject().hasAsset(parentAsset->getId()));
    CHECK_FALSE(database.getProject().hasAsset(childAsset->getId()));
}

TEST_CASE("RemoveAssetCommand/DeletesUnreferencedLinkOnlyChainAndUndoRestores")
{
    Database database;
    Project& project = database.getProject();

    auto box = std::make_shared<BoxRegionAsset>();
    project.addAsset(box);

    auto voxel = std::make_shared<Voxel1BitResource>();
    project.addAsset(voxel);

    auto material = std::make_shared<MaterialResource>();
    project.addAsset(material);

    REQUIRE(project.linkResource(box->getId(), voxel->getId(), "Volume"));
    REQUIRE(project.linkResource(voxel->getId(), material->getId(), "Material"));

    RemoveAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {      "type",           "RemoveAsset" },
      {   "version",                       1 },
      { "assetGuid", box->getId().toString() }
    }));
    REQUIRE_NOTHROW(cmd.execute(database));
    CHECK_FALSE(project.hasAsset(box->getId()));
    CHECK_FALSE(project.hasAsset(voxel->getId()));
    CHECK_FALSE(project.hasAsset(material->getId()));

    cmd.undo(database);
    CHECK(project.hasAsset(box->getId()));
    CHECK(project.hasAsset(voxel->getId()));
    CHECK(project.hasAsset(material->getId()));
}

TEST_CASE("RemoveAssetCommand/KeepsSharedLinkedResourcesWhenAnotherHostExists")
{
    Database database;
    Project& project = database.getProject();

    auto boxA = std::make_shared<BoxRegionAsset>();
    project.addAsset(boxA);
    auto boxB = std::make_shared<BoxRegionAsset>();
    project.addAsset(boxB);

    auto voxel = std::make_shared<Voxel1BitResource>();
    project.addAsset(voxel);

    auto material = std::make_shared<MaterialResource>();
    project.addAsset(material);

    REQUIRE(project.linkResource(boxA->getId(), voxel->getId(), "Volume"));
    REQUIRE(project.linkResource(boxB->getId(), voxel->getId(), "Volume"));
    REQUIRE(project.linkResource(voxel->getId(), material->getId(), "Material"));

    RemoveAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {      "type",            "RemoveAsset" },
      {   "version",                        1 },
      { "assetGuid", boxA->getId().toString() }
    }));
    REQUIRE_NOTHROW(cmd.execute(database));
    CHECK_FALSE(project.hasAsset(boxA->getId()));
    CHECK(project.hasAsset(boxB->getId()));
    CHECK(project.hasAsset(voxel->getId()));
    CHECK(project.hasAsset(material->getId()));
}
#endif
