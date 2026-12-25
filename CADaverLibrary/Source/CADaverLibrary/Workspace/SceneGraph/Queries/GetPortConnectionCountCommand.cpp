#include "Workspace/SceneGraph/Queries/GetPortConnectionCountCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

GetPortConnectionCountCommand::GetPortConnectionCountCommand() {}

GetPortConnectionCountCommand::~GetPortConnectionCountCommand() {}

std::string GetPortConnectionCountCommand::getType() const
{
    return "GetPortConnectionCount";
}

int GetPortConnectionCountCommand::getVersion() const
{
    return 1;
}

std::string GetPortConnectionCountCommand::getDescription() const
{
    return "Command: GetPortConnectionCount\n"
           "Version: 1\n"
           "Purpose: Queries the number of active PortConnections involving a specific port GUID.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetPortConnectionCount\",\n"
           "  \"version\": 1,\n"
           "  \"port\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetPortConnectionCount\",\n"
           "  \"version\": 1,\n"
           "  \"port\": <string>,\n"
           "  \"count\": <size_t>\n"
           "}";
}

void GetPortConnectionCountCommand::setInput(const Polyglot::Node& input)
{
    port = CADacomb::GUID(input["port"].asString());
}

Polyglot::Node GetPortConnectionCountCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  owner = graph->getPortOwner(port).lock();
    if (!owner)
    {
        return createErrorResponse("PortNotFound", "Port not found: " + port.toString());
    }

    size_t count = 0;
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConnection : graph->getConnections(owner->getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> connection = weakConnection.lock();
        if (connection && (connection->getParentPortId() == port || connection->getChildPortId() == port))
        {
            count++;
        }
    }

    return createResponse({
      {  "port", port.toString() },
      { "count",           count }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetPortConnectionCountCommand/CountsPortConnectionsOrPortNotFound")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  node  = graph->getNode(asset->getId()).lock();
    REQUIRE(node != nullptr);
    REQUIRE_FALSE(node->getPorts().empty());

    CADacomb::GUID portId = node->getPorts().front()->getId();

    GetPortConnectionCountCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "port", portId.toString() }
    }));
    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "GetPortConnectionCount");
    CHECK(res.at("port").get<std::string>() == portId.toString());
    CHECK(res.at("count").get<size_t>() == 1);

    cmd.setInput(Polyglot::Node({
      { "port", CADacomb::GUID::random().toString() }
    }));
    nlohmann::json err = cmd.execute(database).toJson();
    CHECK(err.at("type").get<std::string>() == "Error");
    CHECK(err.at("errorType").get<std::string>() == "PortNotFound");
}
#endif
