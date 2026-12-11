#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"

#include <nlohmann/json.hpp>
#include <unordered_set>

SceneGraphViewModel::SceneGraphViewModel() {}

SceneGraphViewModel::~SceneGraphViewModel() {}

void SceneGraphViewModel::refresh(GatedDatabase& gatedDatabase)
{
    size_t currentRevision = gatedDatabase.getStateRevision();
    if (lastDatabase == &gatedDatabase && lastStateRevision == currentRevision)
    {
        return;
    }

    nodes.clear();
    connections.clear();
    nodeIndexByGuid.clear();

    nlohmann::json graphRes = gatedDatabase
                                .execute({
                                  {    "type", "GetSceneGraph" },
                                  { "version",               1 }
    })
                                .toJson();
    if (graphRes.at("type").get<std::string>() != "GetSceneGraph")
    {
        return;
    }

    const nlohmann::json& sceneGraphJson = graphRes.at("sceneGraph");
    rootNode                             = CADacomb::GUID(sceneGraphJson.at("RootNodeId").get<std::string>());

    for (const nlohmann::json& nodeJson : sceneGraphJson.at("Nodes"))
    {
        std::string nodeIdStr      = nodeJson.at("Id").get<std::string>();
        nodeIndexByGuid[nodeIdStr] = nodes.size();
        nodes.emplace_back(nodeIdStr);
    }

    for (const nlohmann::json& connJson : sceneGraphJson.at("Connections"))
    {
        std::string parentStr     = connJson.at("ParentNodeId").get<std::string>();
        std::string parentPortStr = connJson.at("ParentPortId").get<std::string>();
        std::string childStr      = connJson.at("ChildNodeId").get<std::string>();
        std::string childPortStr  = connJson.at("ChildPortId").get<std::string>();

        std::unordered_map<std::string, size_t>::const_iterator parentIt = nodeIndexByGuid.find(parentStr);
        std::unordered_map<std::string, size_t>::const_iterator childIt  = nodeIndexByGuid.find(childStr);
        if (parentIt == nodeIndexByGuid.end() || childIt == nodeIndexByGuid.end())
        {
            continue;
        }

        SceneGraphConnectionItem connItem;
        connItem.setConnection(CADacomb::GUID(connJson.at("Id").get<std::string>()));
        connItem.setMode(CADacomb::SceneGraph::connectionModeFromString(connJson.at("Mode").get<std::string>()));
        connItem.setParent(CADacomb::GUID(parentStr));
        connItem.setParentPort(CADacomb::GUID(parentPortStr));
        connItem.setChild(CADacomb::GUID(childStr));
        connItem.setChildPort(CADacomb::GUID(childPortStr));
        connItem.setParentNodeIndex(parentIt->second);
        connItem.setChildNodeIndex(childIt->second);
        connections.push_back(std::move(connItem));
    }

    lastDatabase      = &gatedDatabase;
    lastStateRevision = currentRevision;
}

const CADacomb::GUID& SceneGraphViewModel::getRootNode() const
{
    return rootNode;
}

const std::vector<CADacomb::GUID>& SceneGraphViewModel::getNodes() const
{
    return nodes;
}

const std::vector<SceneGraphConnectionItem>& SceneGraphViewModel::getConnections() const
{
    return connections;
}

bool SceneGraphViewModel::hasNode(const CADacomb::GUID& nodeId) const
{
    return nodeIndexByGuid.find(nodeId.toString()) != nodeIndexByGuid.end();
}

size_t SceneGraphViewModel::getNodeIndex(const CADacomb::GUID& nodeId) const
{
    return nodeIndexByGuid.at(nodeId.toString());
}

std::vector<size_t> SceneGraphViewModel::getAttachedChildren(size_t parentNodeIndex) const
{
    std::vector<size_t> result;
    for (const SceneGraphConnectionItem& conn : connections)
    {
        if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && conn.getParentNodeIndex() == parentNodeIndex)
        {
            result.push_back(conn.getChildNodeIndex());
        }
    }
    return result;
}

std::vector<size_t> SceneGraphViewModel::getFreeRootIndices() const
{
    std::unordered_set<size_t> connectedChildren;
    for (const SceneGraphConnectionItem& conn : connections)
    {
        connectedChildren.insert(conn.getChildNodeIndex());
    }

    std::vector<size_t> result;
    for (size_t i = 0; i < nodes.size(); i++)
    {
        if (nodes[i] != rootNode && connectedChildren.find(i) == connectedChildren.end())
        {
            result.push_back(i);
        }
    }
    return result;
}

CADacomb::GUID SceneGraphViewModel::findParentAttachment(const CADacomb::GUID& childNodeId) const
{
    for (const SceneGraphConnectionItem& conn : connections)
    {
        if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && conn.getChild() == childNodeId)
        {
            return conn.getConnection();
        }
    }
    return CADacomb::GUID();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SceneGraphViewModel/RefreshesRootAttachedAndFreeNodes")
{
    GatedDatabase  gatedDatabase;
    Polyglot::Node cubeRes = gatedDatabase.execute({
      {    "type", "GenerateBaseShape" },
      { "version",                   1 },
      {   "shape",              "cube" }
    });
    CADacomb::GUID cubeGuid(cubeRes["assetGuid"].asString());

    Polyglot::Node noteRes = gatedDatabase.execute({
      {    "type", "CreateTextNote" },
      { "version",                1 },
      {    "name",       "FreeNote" },
      {    "text",          "Hello" },
      {  "parent",               "" }
    });
    CADacomb::GUID noteGuid(noteRes["asset"].asString());

    SceneGraphViewModel model;
    model.refresh(gatedDatabase);

    CADacomb::GUID noteAttach = model.findParentAttachment(noteGuid);
    REQUIRE_FALSE(noteAttach.isEmpty());
    gatedDatabase.execute({
      {       "type",     "DisconnectPorts" },
      {    "version",                     1 },
      { "connection", noteAttach.toString() }
    });
    model.refresh(gatedDatabase);

    CHECK_FALSE(model.getRootNode().isEmpty());
    CHECK(model.getNodes().size() == 3);
    CHECK(model.getConnections().size() == 1);
    REQUIRE(model.hasNode(cubeGuid));
    REQUIRE(model.hasNode(noteGuid));
    std::vector<size_t> freeRoots = model.getFreeRootIndices();
    REQUIRE(freeRoots.size() == 1);
    CHECK(model.getNodes()[freeRoots[0]] == noteGuid);
}

TEST_CASE("SceneGraphViewModel/AttachedTextNoteIsNotFree")
{
    GatedDatabase  gatedDatabase;
    Polyglot::Node cubeRes = gatedDatabase.execute({
      {    "type", "GenerateBaseShape" },
      { "version",                   1 },
      {   "shape",              "cube" }
    });
    CADacomb::GUID cubeGuid(cubeRes["assetGuid"].asString());

    Polyglot::Node noteRes = gatedDatabase.execute({
      {    "type",    "CreateTextNote" },
      { "version",                   1 },
      {    "name",              "Note" },
      {    "text",             "Hello" },
      {  "parent", cubeGuid.toString() }
    });
    CADacomb::GUID noteGuid(noteRes["asset"].asString());

    SceneGraphViewModel model;
    model.refresh(gatedDatabase);

    REQUIRE(model.hasNode(noteGuid));
    CHECK(model.getFreeRootIndices().empty());
    CHECK(model.getAttachedChildren(model.getNodeIndex(cubeGuid)).size() == 1);
}

TEST_CASE("SceneGraphViewModel/LinkedPhysicsResourceIsNotFree")
{
    GatedDatabase  gatedDatabase;
    Polyglot::Node cubeRes = gatedDatabase.execute({
      {    "type", "GenerateBaseShape" },
      { "version",                   1 },
      {   "shape",              "cube" }
    });
    CADacomb::GUID cubeGuid(cubeRes["assetGuid"].asString());

    Polyglot::Node rbRes = gatedDatabase.execute({
      {     "type",   "CreateRigidBody" },
      {  "version",                   1 },
      {     "name",         "RigidBody" },
      { "isStatic",               false },
      {   "target", cubeGuid.toString() }
    });
    CADacomb::GUID rbGuid(rbRes["asset"].asString());

    SceneGraphViewModel model;
    model.refresh(gatedDatabase);

    REQUIRE(model.hasNode(rbGuid));
    CHECK(model.getFreeRootIndices().empty());
}
#endif
