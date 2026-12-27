#include "CADaverClient/SceneGraph/SceneGraphViewModel.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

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

    Polyglot::Node graphRes = gatedDatabase.execute({
      {    "type", "GetSceneGraph" },
      { "version",               1 }
    });
    if (graphRes["type"].asString() != "GetSceneGraph")
    {
        return;
    }

    const Polyglot::Node& sceneGraphNode = graphRes["sceneGraph"];
    rootNode                             = CADacomb::GUID(sceneGraphNode["RootNodeId"].asString());

    for (const Polyglot::Node& nodeItem : sceneGraphNode["Nodes"].asArray())
    {
        std::string nodeIdStr      = nodeItem["Id"].asString();
        nodeIndexByGuid[nodeIdStr] = nodes.size();
        nodes.emplace_back(nodeIdStr);
    }

    for (const Polyglot::Node& connNode : sceneGraphNode["Connections"].asArray())
    {
        std::string parentStr     = connNode["ParentNodeId"].asString();
        std::string parentPortStr = connNode["ParentPortId"].asString();
        std::string childStr      = connNode["ChildNodeId"].asString();
        std::string childPortStr  = connNode["ChildPortId"].asString();

        std::unordered_map<std::string, size_t>::const_iterator parentIt = nodeIndexByGuid.find(parentStr);
        std::unordered_map<std::string, size_t>::const_iterator childIt  = nodeIndexByGuid.find(childStr);
        if (parentIt == nodeIndexByGuid.end() || childIt == nodeIndexByGuid.end())
        {
            continue;
        }

        SceneGraphConnectionItem connItem;
        connItem.setConnection(CADacomb::GUID(connNode["Id"].asString()));
        connItem.setMode(CADacomb::SceneGraph::connectionModeFromString(connNode["Mode"].asString()));
        connItem.setParent(CADacomb::GUID(parentStr));
        connItem.setParentPort(CADacomb::GUID(parentPortStr));
        connItem.setChild(CADacomb::GUID(childStr));
        connItem.setChildPort(CADacomb::GUID(childPortStr));
        connItem.setParentNodeIndex(parentIt->second);
        connItem.setChildNodeIndex(childIt->second);
        connections.push_back(std::move(connItem));
    }

    lastDatabase         = &gatedDatabase;
    lastSnapshot         = nullptr;
    lastProject          = nullptr;
    lastStateRevision    = currentRevision;
    lastTopologyRevision = std::numeric_limits<size_t>::max();
}

void SceneGraphViewModel::refresh(const ProjectSnapshot& snapshot)
{
    size_t currentRevision = snapshot.getStateRevision();
    if (lastSnapshot == &snapshot && lastStateRevision == currentRevision)
    {
        return;
    }

    nodes.clear();
    connections.clear();
    nodeIndexByGuid.clear();

    rootNode = snapshot.getRootNodeId();
    if (!rootNode.isEmpty())
    {
        std::string rootStr      = rootNode.toString();
        nodeIndexByGuid[rootStr] = nodes.size();
        nodes.push_back(rootNode);
    }

    for (const AssetSnapshot& asset : snapshot.getAssets())
    {
        std::string nodeIdStr = asset.getId().toString();
        if (nodeIndexByGuid.find(nodeIdStr) == nodeIndexByGuid.end())
        {
            nodeIndexByGuid[nodeIdStr] = nodes.size();
            nodes.push_back(asset.getId());
        }
    }

    connections.reserve(snapshot.getConnections().size());
    for (const ConnectionSnapshot& conn : snapshot.getConnections())
    {
        std::unordered_map<std::string, size_t>::const_iterator parentIt = nodeIndexByGuid.find(conn.getParentNodeId().toString());
        std::unordered_map<std::string, size_t>::const_iterator childIt  = nodeIndexByGuid.find(conn.getChildNodeId().toString());
        if (parentIt == nodeIndexByGuid.end() || childIt == nodeIndexByGuid.end())
        {
            continue;
        }

        SceneGraphConnectionItem connItem;
        connItem.setConnection(conn.getId());
        connItem.setMode(conn.getMode());
        connItem.setParent(conn.getParentNodeId());
        connItem.setParentPort(conn.getParentPortId());
        connItem.setChild(conn.getChildNodeId());
        connItem.setChildPort(conn.getChildPortId());
        connItem.setParentNodeIndex(parentIt->second);
        connItem.setChildNodeIndex(childIt->second);
        connections.push_back(std::move(connItem));
    }

    lastDatabase         = nullptr;
    lastSnapshot         = &snapshot;
    lastProject          = nullptr;
    lastStateRevision    = currentRevision;
    lastTopologyRevision = std::numeric_limits<size_t>::max();
}

void SceneGraphViewModel::refresh(const ProjectReadView& readView)
{
    const Project& project         = readView.getProject();
    size_t         topologyRev     = readView.getTopologyRevision();
    size_t         currentStateRev = readView.getStateRevision();
    if (lastProject == &project && lastTopologyRevision == topologyRev && lastStateRevision == currentStateRev)
    {
        return;
    }

    nodes.clear();
    connections.clear();
    nodeIndexByGuid.clear();

    rootNode = project.getRootAssetId();
    if (!rootNode.isEmpty())
    {
        std::string rootStr      = rootNode.toString();
        nodeIndexByGuid[rootStr] = nodes.size();
        nodes.push_back(rootNode);
    }

    for (const std::shared_ptr<const Asset>& asset : project.getAssets())
    {
        if (!asset)
        {
            continue;
        }
        std::string nodeIdStr = asset->getId().toString();
        if (nodeIndexByGuid.find(nodeIdStr) == nodeIndexByGuid.end())
        {
            nodeIndexByGuid[nodeIdStr] = nodes.size();
            nodes.push_back(asset->getId());
        }
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (graph)
    {
        const std::vector<std::shared_ptr<CADacomb::SceneGraph::PortConnection>>& graphConns = graph->getConnections();
        connections.reserve(graphConns.size());
        for (const std::shared_ptr<CADacomb::SceneGraph::PortConnection>& conn : graphConns)
        {
            if (!conn)
            {
                continue;
            }
            std::unordered_map<std::string, size_t>::const_iterator parentIt = nodeIndexByGuid.find(conn->getParentNodeId().toString());
            std::unordered_map<std::string, size_t>::const_iterator childIt  = nodeIndexByGuid.find(conn->getChildNodeId().toString());
            if (parentIt == nodeIndexByGuid.end() || childIt == nodeIndexByGuid.end())
            {
                continue;
            }

            SceneGraphConnectionItem connItem;
            connItem.setConnection(conn->getId());
            connItem.setMode(conn->getMode());
            connItem.setParent(conn->getParentNodeId());
            connItem.setParentPort(conn->getParentPortId());
            connItem.setChild(conn->getChildNodeId());
            connItem.setChildPort(conn->getChildPortId());
            connItem.setParentNodeIndex(parentIt->second);
            connItem.setChildNodeIndex(childIt->second);
            connections.push_back(std::move(connItem));
        }
    }

    lastDatabase         = nullptr;
    lastSnapshot         = nullptr;
    lastProject          = &project;
    lastStateRevision    = currentStateRev;
    lastTopologyRevision = topologyRev;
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
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",         "cube" }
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
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",         "cube" }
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
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",         "cube" }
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

TEST_CASE("SceneGraphViewModel/RefreshesFromProjectSnapshotWithoutCommands")
{
    GatedDatabase  gatedDatabase;
    Polyglot::Node cubeRes = gatedDatabase.execute({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",         "cube" }
    });
    CADacomb::GUID cubeGuid(cubeRes["assetGuid"].asString());

    Polyglot::Node  snapRes  = gatedDatabase.execute({
      {    "type", "GetProjectSnapshot" },
      { "version",                    1 }
    });
    ProjectSnapshot snapshot = ProjectSnapshot::fromNode(snapRes["snapshot"]);
    snapshot.setStateRevision(gatedDatabase.getStateRevision());

    size_t commandCount = 0;
    gatedDatabase.setOnExecuteCommandCallback(
      [&commandCount](const Polyglot::Node&) -> bool
      {
          commandCount++;
          return true;
      });

    SceneGraphViewModel model;
    model.refresh(snapshot);

    CHECK(commandCount == 0u);
    CHECK(model.getRootNode() == snapshot.getRootNodeId());
    CHECK(model.getNodes().size() == 2u);
    CHECK(model.getConnections().size() == 1u);
    REQUIRE(model.hasNode(cubeGuid));
}

TEST_CASE("SceneGraphViewModel/RefreshesFromProjectReadViewWithoutCommands")
{
    GatedDatabase  gatedDatabase;
    Polyglot::Node cubeRes = gatedDatabase.execute({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",         "cube" }
    });
    CADacomb::GUID cubeGuid(cubeRes["assetGuid"].asString());

    size_t commandCount = 0;
    gatedDatabase.setOnExecuteCommandCallback(
      [&commandCount](const Polyglot::Node&) -> bool
      {
          commandCount++;
          return true;
      });

    std::unique_ptr<ProjectReadView> readView = gatedDatabase.getReadView();
    SceneGraphViewModel              model;
    model.refresh(*readView);

    CHECK(commandCount == 0u);
    CHECK(model.getRootNode() == readView->getProject().getRootAssetId());
    CHECK(model.getNodes().size() == 2u);
    CHECK(model.getConnections().size() == 1u);
    REQUIRE(model.hasNode(cubeGuid));
}
#endif
