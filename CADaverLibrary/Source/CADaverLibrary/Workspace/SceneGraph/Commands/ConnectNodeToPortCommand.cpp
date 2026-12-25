#include "Workspace/SceneGraph/Commands/ConnectNodeToPortCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

ConnectNodeToPortCommand::ConnectNodeToPortCommand() {}

ConnectNodeToPortCommand::~ConnectNodeToPortCommand() {}

std::string ConnectNodeToPortCommand::getType() const
{
    return "ConnectNodeToPort";
}

int ConnectNodeToPortCommand::getVersion() const
{
    return 1;
}

std::string ConnectNodeToPortCommand::getDescription() const
{
    return "Command: ConnectNodeToPort\n"
           "Version: 1\n"
           "Purpose: Connects a SceneNode to a target port by finding a compatible counterpart port and preserving world transform for Attach.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConnectNodeToPort\",\n"
           "  \"version\": 1,\n"
           "  \"port\": <string>,\n"
           "  \"node\": <string>,\n"
           "  \"mode\": \"Attach\" | \"Link\"\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConnectNodeToPort\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>\n"
           "}";
}

void ConnectNodeToPortCommand::setInput(const Polyglot::Node& input)
{
    port = CADacomb::GUID(input["port"].asString());
    node = CADacomb::GUID(input["node"].asString());
    mode = CADacomb::SceneGraph::connectionModeFromString(input["mode"].asString());
}

Polyglot::Node ConnectNodeToPortCommand::execute(Database& database)
{
    executed = false;
    previousConnections.clear();

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  ownerNode  = graph->getPortOwner(port).lock();
    std::shared_ptr<const CADacomb::SceneGraph::Port>       targetPort = ownerNode ? ownerNode->getPort(port).lock() : nullptr;
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  otherNode  = graph->getNode(node).lock();

    if (!ownerNode || !targetPort || !otherNode || ownerNode->getId() == otherNode->getId())
    {
        return createErrorResponse("CannotConnect", "Unable to resolve ports for connection");
    }

    std::shared_ptr<const CADacomb::SceneGraph::Port> otherPort;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& candidate : otherNode->getPorts())
    {
        if (targetPort->isCompatibleWith(*candidate))
        {
            otherPort = candidate;
            break;
        }
    }

    if (!otherPort)
    {
        return createErrorResponse("CannotConnect", "No compatible port found on dragged node");
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> parentNode = ownerNode;
    std::shared_ptr<const CADacomb::SceneGraph::Port>      parentPort = targetPort;
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> childNode  = otherNode;
    std::shared_ptr<const CADacomb::SceneGraph::Port>      childPort  = otherPort;

    if (targetPort->getGender() == CADacomb::SceneGraph::PortGender::Male)
    {
        parentNode = otherNode;
        parentPort = otherPort;
        childNode  = ownerNode;
        childPort  = targetPort;
    }

    std::vector<double> parentParameters = parentPort->getDefaultParameters();
    glm::dmat4          localOffset(1.0);

    if (mode == CADacomb::SceneGraph::ConnectionMode::Attach)
    {
        if (isAncestor(*graph, childNode->getId(), parentNode->getId()))
        {
            return createErrorResponse("CannotConnect", "Cannot attach a node under its own descendant");
        }

        glm::dmat4 parentWorld = graph->getWorldTransform(parentNode->getId());
        glm::dmat4 childWorld  = graph->getWorldTransform(childNode->getId());
        glm::dmat4 targetLocal = glm::inverse(parentWorld) * childWorld;
        parentParameters       = parentPort->matrixToPort(targetLocal);
        if (std::dynamic_pointer_cast<const CADacomb::SceneGraph::FixedPort>(parentPort))
        {
            localOffset = glm::dmat4(1.0);
        }
        else
        {
            glm::dmat4 portMatrix = parentPort->portToMatrix(parentParameters);
            localOffset           = glm::inverse(parentWorld * portMatrix) * childWorld;
        }

        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = graph->getParentAttachment(childNode->getId()).lock();
        if (existing)
        {
            previousConnections.push_back(*existing);
            database.getProject().getAssetRegistry().disconnect(existing->getId());
        }
    }
    else
    {
        if (parentPort->getMaxLinks() == 1)
        {
            for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& connWeak : graph->getConnections(parentNode->getId(), parentPort->getId()))
            {
                std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = connWeak.lock();
                if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
                {
                    previousConnections.push_back(*conn);
                    database.getProject().getAssetRegistry().disconnect(conn->getId());
                }
            }
        }
        if (childPort->getMaxLinks() == 1)
        {
            for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& connWeak : graph->getConnections(childNode->getId(), childPort->getId()))
            {
                std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = connWeak.lock();
                if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
                {
                    previousConnections.push_back(*conn);
                    database.getProject().getAssetRegistry().disconnect(conn->getId());
                }
            }
        }
    }

    CADacomb::SceneGraph::PortConnection portConnection;
    portConnection.setMode(mode);
    portConnection.setParentNodeId(parentNode->getId());
    portConnection.setParentPortId(parentPort->getId());
    portConnection.setParentParameters(parentParameters);
    portConnection.setChildNodeId(childNode->getId());
    portConnection.setChildPortId(childPort->getId());
    portConnection.setChildParameters(childPort->getDefaultParameters());
    portConnection.setLocalOffset(localOffset);

    if (!database.getProject().getAssetRegistry().connect(portConnection))
    {
        for (const CADacomb::SceneGraph::PortConnection& prev : previousConnections)
        {
            database.getProject().getAssetRegistry().connect(prev);
        }
        previousConnections.clear();
        return createErrorResponse("CannotConnect", "Unable to connect node to port");
    }

    createdConnection = portConnection;
    executed          = true;

    if (mode == CADacomb::SceneGraph::ConnectionMode::Link)
    {
        std::shared_ptr<Asset> childAsset = database.getProject().getAsset(childNode->getId());
        if (childAsset)
        {
            childAsset->markModified();
        }
        std::shared_ptr<Asset> parentAsset = database.getProject().getAsset(parentNode->getId());
        if (parentAsset)
        {
            parentAsset->markModified();
        }
    }

    return createResponse({
      { "connection", createdConnection.getId().toString() }
    });
}

bool ConnectNodeToPortCommand::isUndoable() const
{
    return executed;
}

void ConnectNodeToPortCommand::undo(Database& database)
{
    database.getProject().getAssetRegistry().disconnect(createdConnection.getId());
    for (const CADacomb::SceneGraph::PortConnection& prev : previousConnections)
    {
        database.getProject().getAssetRegistry().connect(prev);
    }
}

void ConnectNodeToPortCommand::redo(Database& database)
{
    for (const CADacomb::SceneGraph::PortConnection& prev : previousConnections)
    {
        database.getProject().getAssetRegistry().disconnect(prev.getId());
    }
    database.getProject().getAssetRegistry().connect(createdConnection);
}

size_t ConnectNodeToPortCommand::getUndoSize() const
{
    return sizeof(*this) + previousConnections.size() * sizeof(CADacomb::SceneGraph::PortConnection);
}

bool ConnectNodeToPortCommand::isAncestor(const CADacomb::SceneGraph::SceneGraph& graph, const CADacomb::GUID& potentialAncestorId, const CADacomb::GUID& nodeId) const
{
    CADacomb::GUID current = nodeId;
    for (size_t depth = 0; depth < 256; depth++)
    {
        if (current == potentialAncestorId)
        {
            return true;
        }
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttach = graph.getParentAttachment(current).lock();
        if (!parentAttach)
        {
            return false;
        }
        current = parentAttach->getParentNodeId();
    }
    return false;
}

#ifdef ISTESTPROJECT
#include "Workspace/SceneGraph/NodeAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConnectNodeToPortCommand/AttachesNodeAndSupportsUndoRedo")
{
    Database database;
    auto     parentAsset = std::make_shared<NodeAsset>();
    auto     childAsset  = std::make_shared<NodeAsset>();
    database.getProject().addAsset(parentAsset);
    database.getProject().addAsset(childAsset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  parentNode = graph->getNode(parentAsset->getId()).lock();
    REQUIRE(parentNode != nullptr);

    CADacomb::GUID basePortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& p : parentNode->getPorts())
    {
        if (p->getGender() == CADacomb::SceneGraph::PortGender::Female)
        {
            basePortId = p->getId();
            break;
        }
    }
    REQUIRE_FALSE(basePortId.isEmpty());

    ConnectNodeToPortCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "port",          basePortId.toString() },
      { "node", childAsset->getId().toString() },
      { "mode",                       "Attach" }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "ConnectNodeToPort");
    CHECK(cmd.isUndoable());

    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> attach = graph->getParentAttachment(childAsset->getId()).lock();
    REQUIRE(attach != nullptr);
    CHECK(attach->getParentNodeId() == parentAsset->getId());

    cmd.undo(database);
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> afterUndo = graph->getParentAttachment(childAsset->getId()).lock();
    REQUIRE(afterUndo != nullptr);
    CHECK(afterUndo->getParentNodeId() != parentAsset->getId());

    cmd.redo(database);
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> afterRedo = graph->getParentAttachment(childAsset->getId()).lock();
    REQUIRE(afterRedo != nullptr);
    CHECK(afterRedo->getParentNodeId() == parentAsset->getId());
}
#endif
