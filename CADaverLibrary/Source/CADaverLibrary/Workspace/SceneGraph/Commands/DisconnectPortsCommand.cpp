#include "Workspace/SceneGraph/Commands/DisconnectPortsCommand.h"

#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

DisconnectPortsCommand::DisconnectPortsCommand() {}

DisconnectPortsCommand::~DisconnectPortsCommand() {}

std::string DisconnectPortsCommand::getType() const
{
    return "DisconnectPorts";
}

int DisconnectPortsCommand::getVersion() const
{
    return 1;
}

std::string DisconnectPortsCommand::getDescription() const
{
    return "Command: DisconnectPorts\n"
           "Version: 1\n"
           "Purpose: Disconnects an existing PortConnection in the SceneGraph.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"DisconnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"DisconnectPorts\",\n"
           "  \"version\": 1\n"
           "}";
}

bool DisconnectPortsCommand::isReadOnly() const
{
    return false;
}

void DisconnectPortsCommand::setInput(const Polyglot::Node& input)
{
    connection = CADacomb::GUID(input["connection"].asString());
}

Polyglot::Node DisconnectPortsCommand::execute(Database& database)
{
    std::shared_ptr<CADacomb::SceneGraph::SceneGraph>           graph    = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = graph->getConnection(connection).lock();
    if (!existing)
    {
        return createErrorResponse("ConnectionNotFound", "Connection not found: " + connection.toString());
    }

    removedConnection = *existing;
    if (!graph->disconnect(connection))
    {
        return createErrorResponse("DisconnectFailed", "Failed to disconnect connection: " + connection.toString());
    }

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(removedConnection.getChildNodeId());
    if (childAsset)
    {
        childAsset->markModified();
    }

    return createResponse();
}

bool DisconnectPortsCommand::isUndoable() const
{
    return true;
}

void DisconnectPortsCommand::undo(Database& database)
{
    database.getProject().getSceneGraph().lock()->connect(removedConnection);

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(removedConnection.getChildNodeId());
    if (childAsset)
    {
        childAsset->markModified();
    }
}

void DisconnectPortsCommand::redo(Database& database)
{
    database.getProject().getSceneGraph().lock()->disconnect(connection);

    std::shared_ptr<Asset> childAsset = database.getProject().getAsset(removedConnection.getChildNodeId());
    if (childAsset)
    {
        childAsset->markModified();
    }
}

size_t DisconnectPortsCommand::getUndoSize() const
{
    return sizeof(DisconnectPortsCommand) + (removedConnection.getParentParameters().size() + removedConnection.getChildParameters().size()) * sizeof(double);
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("DisconnectPortsCommand/DisconnectUndoRedoAndNotFound")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph      = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> attachment = graph->getParentAttachment(asset->getId()).lock();
    REQUIRE(attachment != nullptr);

    CADacomb::GUID connectionId = attachment->getId();

    DisconnectPortsCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "connection", connectionId.toString() }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "DisconnectPorts");
    CHECK(graph->getParentAttachment(asset->getId()).expired());

    cmd.undo(database);
    CHECK_FALSE(graph->getConnection(connectionId).expired());
    CHECK_FALSE(graph->getParentAttachment(asset->getId()).expired());

    cmd.redo(database);
    CHECK(graph->getConnection(connectionId).expired());

    DisconnectPortsCommand missing;
    missing.setInput(Polyglot::Node({
      { "connection", CADacomb::GUID::random().toString() }
    }));
    nlohmann::json err = missing.execute(database).toJson();
    CHECK(err.at("type").get<std::string>() == "Error");
    CHECK(err.at("errorType").get<std::string>() == "ConnectionNotFound");
}
#endif
