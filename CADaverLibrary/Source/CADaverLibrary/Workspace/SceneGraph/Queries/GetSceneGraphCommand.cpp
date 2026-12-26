#include "Workspace/SceneGraph/Queries/GetSceneGraphCommand.h"

#include "CADacomb/Scene/Asset/Asset.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

GetSceneGraphCommand::GetSceneGraphCommand() {}

GetSceneGraphCommand::~GetSceneGraphCommand() {}

std::string GetSceneGraphCommand::getType() const
{
    return "GetSceneGraph";
}

int GetSceneGraphCommand::getVersion() const
{
    return 1;
}

std::string GetSceneGraphCommand::getDescription() const
{
    return "Command: GetSceneGraph\n"
           "Version: 1\n"
           "Purpose: Queries the complete SceneGraph serialized via SceneGraph::toJson().\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSceneGraph\",\n"
           "  \"version\": 1\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSceneGraph\",\n"
           "  \"version\": 1,\n"
           "  \"sceneGraph\": {\n"
           "    \"Version\": 1,\n"
           "    \"RootNodeId\": <string>,\n"
           "    \"Nodes\": [\n"
           "      {\n"
           "        \"Version\": 1,\n"
           "        \"Id\": <string>,\n"
           "        \"Ports\": [\n"
           "          {\n"
           "            \"Version\": 1,\n"
           "            \"ClassName\": <string>,\n"
           "            \"Id\": <string>,\n"
           "            \"Name\": <string>\n"
           "          }\n"
           "        ]\n"
           "      }\n"
           "    ],\n"
           "    \"Connections\": [\n"
           "      {\n"
           "        \"Version\": 1,\n"
           "        \"Id\": <string>,\n"
           "        \"Mode\": \"Attach\" | \"Link\",\n"
           "        \"ParentNodeId\": <string>,\n"
           "        \"ParentPortId\": <string>,\n"
           "        \"ParentParameters\": [<double>, ...],\n"
           "        \"ChildNodeId\": <string>,\n"
           "        \"ChildPortId\": <string>,\n"
           "        \"ChildParameters\": [<double>, ...]\n"
           "      }\n"
           "    ]\n"
           "  }\n"
           "}";
}

bool GetSceneGraphCommand::isReadOnly() const
{
    return true;
}

Polyglot::Node GetSceneGraphCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = database.getProject().getSceneGraph().lock();

    nlohmann::json sceneGraphJson = graph->toJson();
    sceneGraphJson["RootNodeId"]  = database.getProject().getRootAssetId().toString();

    nlohmann::json nodesJson = nlohmann::json::array();
    for (const std::shared_ptr<CADacomb::Scene::Asset>& asset : graph->getAssets().getAssets())
    {
        nlohmann::json portsJson = nlohmann::json::array();
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : asset->getPorts())
        {
            portsJson.push_back(port->toJson());
        }

        nodesJson.push_back({
          { "Version",                         1 },
          {      "Id", asset->getId().toString() },
          {   "Ports",                 portsJson }
        });
    }
    sceneGraphJson["Nodes"] = nodesJson;

    return createResponse({
      { "sceneGraph", sceneGraphJson }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetSceneGraphCommand/ReturnsRootNodesAndConnections")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    GetSceneGraphCommand cmd;
    nlohmann::json       res   = cmd.execute(database).toJson();
    const nlohmann::json graph = res.at("sceneGraph");

    CHECK(res.at("type").get<std::string>() == "GetSceneGraph");
    CHECK(res.at("version").get<int>() == 1);
    CHECK(graph.at("Version").get<int>() == 1);
    CHECK_FALSE(graph.at("RootNodeId").get<std::string>().empty());
    CHECK(graph.at("Nodes").size() == 2);
    CHECK(graph.at("Connections").size() == 1);
    CHECK(graph.at("Connections")[0].at("Mode").get<std::string>() == "Attach");
    CHECK(graph.at("Connections")[0].at("ChildNodeId").get<std::string>() == asset->getId().toString());
}
#endif
