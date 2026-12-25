#include "Workspace/SceneGraph/Queries/GetNodeConnectionsCommand.h"

#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

GetNodeConnectionsCommand::GetNodeConnectionsCommand() {}

GetNodeConnectionsCommand::~GetNodeConnectionsCommand() {}

std::string GetNodeConnectionsCommand::getType() const
{
    return "GetNodeConnections";
}

int GetNodeConnectionsCommand::getVersion() const
{
    return 1;
}

std::string GetNodeConnectionsCommand::getDescription() const
{
    return "Command: GetNodeConnections\n"
           "Version: 1\n"
           "Purpose: Queries all PortConnections involving a specific SceneNode serialized via PortConnection::toJson().\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodeConnections\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodeConnections\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>,\n"
           "  \"connections\": [\n"
           "    {\n"
           "      \"Version\": 1,\n"
           "      \"Id\": <string>,\n"
           "      \"Mode\": \"Attach\" | \"Link\",\n"
           "      \"ParentNodeId\": <string>,\n"
           "      \"ParentPortId\": <string>,\n"
           "      \"ParentParameters\": [<double>, ...],\n"
           "      \"ChildNodeId\": <string>,\n"
           "      \"ChildPortId\": <string>,\n"
           "      \"ChildParameters\": [<double>, ...]\n"
           "    }\n"
           "  ]\n"
           "}";
}

void GetNodeConnectionsCommand::setInput(const Polyglot::Node& input)
{
    node = CADacomb::GUID(input["node"].asString());
}

Polyglot::Node GetNodeConnectionsCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph     = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  sceneNode = graph->getNode(node).lock();
    if (!sceneNode)
    {
        return createErrorResponse("NodeNotFound", "Node not found: " + node.toString());
    }

    nlohmann::json connectionsJson = nlohmann::json::array();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConnection : graph->getConnections(node))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> portConnection = weakConnection.lock();
        if (portConnection)
        {
            connectionsJson.push_back(portConnection->toJson());
        }
    }

    return createResponse({
      {        "node", node.toString() },
      { "connections", connectionsJson }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetNodeConnectionsCommand/ReturnsConnectionsOrNodeNotFound")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    GetNodeConnectionsCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "node", asset->getId().toString() }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "GetNodeConnections");
    CHECK(res.at("node").get<std::string>() == asset->getId().toString());
    CHECK(res.at("connections").size() == 1);
    CHECK(res.at("connections")[0].at("ChildNodeId").get<std::string>() == asset->getId().toString());

    GetNodeConnectionsCommand missing;
    missing.setInput(Polyglot::Node({
      { "node", CADacomb::GUID::random().toString() }
    }));
    nlohmann::json err = missing.execute(database).toJson();
    CHECK(err.at("type").get<std::string>() == "Error");
    CHECK(err.at("errorType").get<std::string>() == "NodeNotFound");
}
#endif
