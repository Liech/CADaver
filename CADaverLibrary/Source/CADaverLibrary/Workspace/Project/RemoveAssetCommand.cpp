#include "Workspace/Project/RemoveAssetCommand.h"

#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Core/Database/Asset.h"
#include "Core/Database/CadaverAssetFactory.h"
#include "Core/Database/Database.h"
#include "Core/Database/CadaverPorts.h"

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

Polyglot::Node RemoveAssetCommand::execute(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    CADacomb::Scene::AssetRegistry&                   registry = database.getProject().getAssetRegistry();
    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph    = database.getProject().getSceneGraph().lock();

    removedAssetIds = collectSubtree(*graph, assetGuid);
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

    return createResponse({
      { "assetGuid", assetGuid.toString() }
    });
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

std::vector<CADacomb::GUID> RemoveAssetCommand::collectSubtree(const CADacomb::SceneGraph::SceneGraph& graph, const CADacomb::GUID& rootId)
{
    std::vector<CADacomb::GUID> result;
    result.push_back(rootId);

    for (size_t i = 0; i < result.size(); i++)
    {
        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakChild : graph.getChildAttachments(result[i]))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> childConn = weakChild.lock();
            if (childConn)
            {
                result.push_back(childConn->getChildNodeId());
            }
        }
    }

    return result;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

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
    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type").get<std::string>() == "RemoveAsset");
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
#endif
