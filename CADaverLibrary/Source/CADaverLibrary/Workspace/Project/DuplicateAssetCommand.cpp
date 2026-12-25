#include "Workspace/Project/DuplicateAssetCommand.h"

#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/CadaverAssetFactory.h"
#include "Core/Database/Database.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Database/Project.h"

#include <limits>
#include <map>

DuplicateAssetCommand::DuplicateAssetCommand() {}

DuplicateAssetCommand::~DuplicateAssetCommand() {}

std::string DuplicateAssetCommand::getType() const
{
    return "DuplicateAsset";
}

int DuplicateAssetCommand::getVersion() const
{
    return 1;
}

std::string DuplicateAssetCommand::getDescription() const
{
    return "Command: DuplicateAsset\n"
           "Version: 1\n"
           "Purpose: Duplicates an asset and its attached subtree as a free node subtree in the SceneGraph.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"DuplicateAsset\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"DuplicateAsset\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

void DuplicateAssetCommand::setInput(const Polyglot::Node& input)
{
    asset = CADacomb::GUID(input["asset"].asString());
}

Polyglot::Node DuplicateAssetCommand::execute(Database& database)
{
    CADacomb::Scene::AssetRegistry&                         registry = database.getProject().getAssetRegistry();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = registry.getSceneGraph().lock();
    if (registry.getAsset(asset).expired())
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + asset.toString());
    }

    std::vector<CADacomb::GUID> subtreeIds = collectSubtree(*graph, asset);

    CADacomb::MemoryResourceStore            resourceStore;
    CadaverAssetFactory                      assetFactory;
    CADacomb::SceneGraph::PortFactory        portFactory = CadaverPorts::createPortFactory();
    std::map<CADacomb::GUID, CADacomb::GUID> nodeMap;
    std::map<CADacomb::GUID, CADacomb::GUID> portMap;
    createdAssets.clear();

    for (const CADacomb::GUID& oldId : subtreeIds)
    {
        std::shared_ptr<const CADacomb::Scene::Asset>          sourceAsset = registry.getAsset(oldId).lock();
        std::shared_ptr<const CADacomb::SceneGraph::SceneNode> oldNode     = graph->getNode(oldId).lock();

        nlohmann::json                          serialized = sourceAsset->toJson(resourceStore);
        std::shared_ptr<CADacomb::Scene::Asset> cloned(assetFactory.fromJson(serialized, resourceStore));
        CADacomb::GUID                          newId = CADacomb::GUID::random();
        cloned->setId(newId);

        registry.addAsset(cloned);

        std::shared_ptr<const CADacomb::SceneGraph::SceneNode> newNode = graph->getNode(newId).lock();
        nodeMap[oldId]                                                 = newId;
        createdAssets.push_back(newId);

        const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& oldPorts = oldNode->getPorts();
        const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& newPorts = newNode->getPorts();
        size_t                                                          shared   = std::min(oldPorts.size(), newPorts.size());
        for (size_t i = 0; i < shared; i++)
        {
            portMap[oldPorts[i]->getId()] = newPorts[i]->getId();
        }
        for (size_t i = shared; i < oldPorts.size(); i++)
        {
            std::unique_ptr<CADacomb::SceneGraph::Port> clonedPort = portFactory.fromJson(oldPorts[i]->toJson());
            CADacomb::GUID                              newPortId  = CADacomb::GUID::random();
            clonedPort->setId(newPortId);
            portMap[oldPorts[i]->getId()] = newPortId;
            registry.addPort(newId, std::move(clonedPort));
        }
    }

    std::vector<CADacomb::SceneGraph::PortConnection> connectionsToAdd;
    for (const std::shared_ptr<CADacomb::SceneGraph::PortConnection>& conn : graph->getConnections())
    {
        bool parentInSubtree = nodeMap.find(conn->getParentNodeId()) != nodeMap.end();
        bool childInSubtree  = nodeMap.find(conn->getChildNodeId()) != nodeMap.end();

        if (parentInSubtree && childInSubtree)
        {
            CADacomb::SceneGraph::PortConnection clonedConn;
            clonedConn.setMode(conn->getMode());
            clonedConn.setParentNodeId(nodeMap.at(conn->getParentNodeId()));
            clonedConn.setParentPortId(portMap.at(conn->getParentPortId()));
            clonedConn.setParentParameters(conn->getParentParameters());
            clonedConn.setChildNodeId(nodeMap.at(conn->getChildNodeId()));
            clonedConn.setChildPortId(portMap.at(conn->getChildPortId()));
            clonedConn.setChildParameters(conn->getChildParameters());
            connectionsToAdd.push_back(std::move(clonedConn));
        }
        else if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && parentInSubtree != childInSubtree)
        {
            CADacomb::GUID externalNodeId = parentInSubtree ? conn->getChildNodeId() : conn->getParentNodeId();
            CADacomb::GUID externalPortId = parentInSubtree ? conn->getChildPortId() : conn->getParentPortId();

            std::shared_ptr<const CADacomb::SceneGraph::SceneNode> externalNode = graph->getNode(externalNodeId).lock();
            std::shared_ptr<const CADacomb::SceneGraph::Port>      externalPort = externalNode->getPort(externalPortId).lock();
            if (externalPort->getMaxLinks() == std::numeric_limits<size_t>::max())
            {
                CADacomb::SceneGraph::PortConnection clonedConn;
                clonedConn.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
                clonedConn.setParentNodeId(parentInSubtree ? nodeMap.at(conn->getParentNodeId()) : conn->getParentNodeId());
                clonedConn.setParentPortId(parentInSubtree ? portMap.at(conn->getParentPortId()) : conn->getParentPortId());
                clonedConn.setParentParameters(conn->getParentParameters());
                clonedConn.setChildNodeId(childInSubtree ? nodeMap.at(conn->getChildNodeId()) : conn->getChildNodeId());
                clonedConn.setChildPortId(childInSubtree ? portMap.at(conn->getChildPortId()) : conn->getChildPortId());
                clonedConn.setChildParameters(conn->getChildParameters());
                connectionsToAdd.push_back(std::move(clonedConn));
            }
        }
    }

    for (const CADacomb::SceneGraph::PortConnection& clonedConn : connectionsToAdd)
    {
        registry.connect(clonedConn);
    }

    CADacomb::GUID                                         dupRootId = nodeMap.at(asset);
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> rootNode  = graph->getRootNode().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> dupRoot   = graph->getNode(dupRootId).lock();
    if (rootNode && dupRoot && !rootNode->getPorts().empty())
    {
        glm::dmat4 sourceWorldTransform = graph->getWorldTransform(asset);
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : dupRoot->getPorts())
        {
            if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
            {
                CADacomb::SceneGraph::PortConnection rootConn;
                rootConn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
                rootConn.setParentNodeId(rootNode->getId());
                rootConn.setParentPortId(rootNode->getPorts()[0]->getId());
                rootConn.setLocalOffset(sourceWorldTransform);
                rootConn.setChildNodeId(dupRootId);
                rootConn.setChildPortId(port->getId());
                registry.connect(rootConn);
                break;
            }
        }
    }

    redoSnapshot = registry.createUndoSnapshot(createdAssets);

    return createResponse({
      { "asset", nodeMap.at(asset).toString() }
    });
}

bool DuplicateAssetCommand::isUndoable() const
{
    return !createdAssets.empty();
}

void DuplicateAssetCommand::undo(Database& database)
{
    for (const CADacomb::GUID& createdId : createdAssets)
    {
        database.getProject().removeAsset(createdId);
    }
}

void DuplicateAssetCommand::redo(Database& database)
{
    CadaverAssetFactory               assetFactory;
    CADacomb::SceneGraph::PortFactory portFactory = CadaverPorts::createPortFactory();
    database.getProject().getAssetRegistry().restoreUndoSnapshot(redoSnapshot, assetFactory, portFactory);
}

size_t DuplicateAssetCommand::getUndoSize() const
{
    return sizeof(DuplicateAssetCommand) + createdAssets.size() * sizeof(CADacomb::GUID);
}

std::vector<CADacomb::GUID> DuplicateAssetCommand::collectSubtree(const CADacomb::SceneGraph::SceneGraph& graph, const CADacomb::GUID& rootId)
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

TEST_CASE("DuplicateAssetCommand/DuplicatesSubtreeAsFreeNodeWithUndoRedo")
{
    Database database;
    auto     makeTriangleMesh = []()
    {
        auto tri      = std::make_unique<CADacomb::Triangulation>();
        tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
        tri->indices  = { 0, 1, 2 };
        return tri;
    };
    auto parentAsset = std::make_shared<TriangulationAsset>();
    parentAsset->setName("Parent");
    parentAsset->setTriangulation(makeTriangleMesh());
    auto childAsset = std::make_shared<TriangulationAsset>();
    childAsset->setName("Child");
    childAsset->setTriangulation(makeTriangleMesh());

    database.getProject().addAsset(parentAsset);
    database.getProject().addAsset(childAsset);

    CADacomb::Scene::AssetRegistry&                         registry = database.getProject().getAssetRegistry();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = registry.getSceneGraph().lock();

    auto           parentBasePort   = std::make_unique<CADacomb::SceneGraph::BasePort>();
    CADacomb::GUID parentBasePortId = parentBasePort->getId();
    REQUIRE(registry.addPort(parentAsset->getId(), std::move(parentBasePort)));

    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> childRootAttach = graph->getParentAttachment(childAsset->getId()).lock();
    REQUIRE(registry.disconnect(childRootAttach->getId()));

    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> childNode = childAsset->getSceneNode().lock();
    CADacomb::SceneGraph::PortConnection                   attachConn;
    attachConn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    attachConn.setParentNodeId(parentAsset->getId());
    attachConn.setParentPortId(parentBasePortId);
    attachConn.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(2.0, 0.0, 0.0)));
    attachConn.setChildNodeId(childAsset->getId());
    attachConn.setChildPortId(childNode->getPorts()[0]->getId());
    REQUIRE(registry.connect(attachConn));

    DuplicateAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "asset", parentAsset->getId().toString() }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "DuplicateAsset");
    CADacomb::GUID dupParentId(res.at("asset").get<std::string>());
    CHECK_FALSE(dupParentId.isEmpty());
    CHECK(dupParentId != parentAsset->getId());
    CHECK(database.getProject().getAssetCount() == 4);
    REQUIRE_FALSE(graph->getParentAttachment(dupParentId).expired());
    CHECK(graph->getParentAttachment(dupParentId).lock()->getParentNodeId() == graph->getRootNode().lock()->getId());
    CHECK(graph->getChildAttachments(dupParentId).size() == 1);

    cmd.undo(database);
    CHECK(database.getProject().getAssetCount() == 2);

    cmd.redo(database);
    CHECK(database.getProject().getAssetCount() == 4);
    REQUIRE_FALSE(graph->getParentAttachment(dupParentId).expired());
    CHECK(graph->getParentAttachment(dupParentId).lock()->getParentNodeId() == graph->getRootNode().lock()->getId());
    CHECK(graph->getChildAttachments(dupParentId).size() == 1);
}
#endif
