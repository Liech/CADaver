#include "Workspace/SceneGraph/Commands/CreateNodeCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Database.h"
#include "Workspace/SceneGraph/NodeAsset.h"

CreateNodeCommand::CreateNodeCommand() {}

CreateNodeCommand::~CreateNodeCommand() {}

std::string CreateNodeCommand::getType() const
{
    return "CreateNode";
}

int CreateNodeCommand::getVersion() const
{
    return 1;
}

std::string CreateNodeCommand::getDescription() const
{
    return "Command: CreateNode\n"
           "Version: 1\n"
           "Purpose: Creates a new NodeAsset in the project and optionally attaches it under a parent node.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateNode\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"parent\": <string> (empty string for Root, or parent asset GUID)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateNode\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateNodeCommand::isReadOnly() const
{
    return false;
}

void CreateNodeCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    parent    = CADacomb::GUID(input["parent"].asString());
}

Polyglot::Node CreateNodeCommand::execute(Database& database)
{
    createdAsset = std::make_shared<NodeAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);
    attachToParent(database);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateNodeCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateNodeCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateNodeCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        attachToParent(database);
    }
}

size_t CreateNodeCommand::getUndoSize() const
{
    return sizeof(CreateNodeCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

void CreateNodeCommand::attachToParent(Database& database) const
{
    if (parent.isEmpty() || !createdAsset)
    {
        return;
    }

    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph       = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::Scene::Asset>     parentAsset = graph->getAssets().getAsset(parent).lock();
    if (!parentAsset)
    {
        return;
    }

    std::shared_ptr<CADacomb::SceneGraph::Port> parentPort;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : parentAsset->getPorts())
    {
        if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Female)
        {
            parentPort = port;
            break;
        }
    }

    CADacomb::GUID childPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : createdAsset->getPorts())
    {
        if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            childPortId = port->getId();
            break;
        }
    }

    if (!parentPort || childPortId.isEmpty())
    {
        return;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(createdAsset->getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = weakConn.lock();
        if (existing && existing->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && existing->getChildNodeId() == createdAsset->getId())
        {
            graph->disconnect(existing->getId());
        }
    }

    CADacomb::SceneGraph::PortConnection connection;
    connection.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    connection.setParentNodeId(parent);
    connection.setParentPortId(parentPort->getId());
    connection.setParentParameters(parentPort->getDefaultParameters());
    connection.setChildNodeId(createdAsset->getId());
    connection.setChildPortId(childPortId);
    graph->connect(connection);
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateNodeCommand/CreatesAttachedToParentAndSupportsUndoRedo")
{
    Database database;
    auto     triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("Part");
    database.getProject().addAsset(triAsset);

    CreateNodeCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                            "Anchor" },
      {    "parent",        triAsset->getId().toString() }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateNode");
    CADacomb::GUID nodeId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(nodeId));

    auto graph            = database.getProject().getSceneGraph().lock();
    bool attachedToParent = false;
    for (const auto& weakConn : graph->getConnections(nodeId))
    {
        auto conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && conn->getParentNodeId() == triAsset->getId())
        {
            attachedToParent = true;
        }
    }
    CHECK(attachedToParent);

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(nodeId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(nodeId));
}
#endif
