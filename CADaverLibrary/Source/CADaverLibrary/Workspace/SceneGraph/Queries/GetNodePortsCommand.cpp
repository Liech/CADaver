#include "Workspace/SceneGraph/Queries/GetNodePortsCommand.h"

#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

GetNodePortsCommand::GetNodePortsCommand() {}

GetNodePortsCommand::~GetNodePortsCommand() {}

std::string GetNodePortsCommand::getType() const
{
    return "GetNodePorts";
}

int GetNodePortsCommand::getVersion() const
{
    return 1;
}

std::string GetNodePortsCommand::getDescription() const
{
    return "Command: GetNodePorts\n"
           "Version: 1\n"
           "Purpose: Queries all ports of a specific SceneNode serialized via Port::toJson().\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodePorts\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodePorts\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>,\n"
           "  \"ports\": [\n"
           "    {\n"
           "      \"Version\": 1,\n"
           "      \"ClassName\": <string>,\n"
           "      \"Id\": <string>,\n"
           "      \"Name\": <string>\n"
           "    }\n"
           "  ]\n"
           "}";
}

void GetNodePortsCommand::setInput(const Polyglot::Node& input)
{
    node = CADacomb::GUID(input["node"].asString());
}

Polyglot::Node GetNodePortsCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph     = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  sceneNode = graph->getNode(node).lock();
    if (!sceneNode)
    {
        return createErrorResponse("NodeNotFound", "Node not found: " + node.toString());
    }

    nlohmann::json portsJson = nlohmann::json::array();
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : sceneNode->getPorts())
    {
        portsJson.push_back(port->toJson());
    }

    return createResponse({
      {  "node", node.toString() },
      { "ports",       portsJson }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetNodePortsCommand/ReturnsPortsOrNodeNotFound")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    GetNodePortsCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "node", asset->getId().toString() }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "GetNodePorts");
    CHECK(res.at("node").get<std::string>() == asset->getId().toString());
    CHECK_FALSE(res.at("ports").empty());
    CHECK(res.at("ports")[0].at("Version").get<int>() == 1);

    GetNodePortsCommand missing;
    missing.setInput(Polyglot::Node({
      { "node", CADacomb::GUID::random().toString() }
    }));
    nlohmann::json err = missing.execute(database).toJson();
    CHECK(err.at("type").get<std::string>() == "Error");
    CHECK(err.at("errorType").get<std::string>() == "NodeNotFound");
}
#endif
