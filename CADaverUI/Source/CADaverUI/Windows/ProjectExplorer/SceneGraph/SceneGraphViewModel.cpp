#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Database/Port/CadaverPorts.h"
#include "Execution/GatedDatabase.h"

#include <nlohmann/json.hpp>
#include <unordered_set>

SceneGraphViewModel::SceneGraphViewModel()
  : portFactory(CadaverPorts::createPortFactory())
  , portColors(CadaverPorts::createPortColorRegistry())
{
}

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

    nlohmann::json assetsRes = gatedDatabase
                                 .execute({
                                   {    "type", "GetAssets" },
                                   { "version",           1 }
    })
                                 .toJson();

    nlohmann::json selectedRes = gatedDatabase
                                   .execute({
                                     {    "type", "GetSelectedAssets" },
                                     { "version",                   1 }
    })
                                   .toJson();

    std::unordered_map<std::string, nlohmann::json> assetByGuid;
    for (const nlohmann::json& assetJson : assetsRes.at("assets"))
    {
        assetByGuid[assetJson.at("assetGuid").get<std::string>()] = assetJson;
    }

    std::unordered_set<std::string> selectedGuids;
    for (const nlohmann::json& selGuid : selectedRes.at("assetGuids"))
    {
        selectedGuids.insert(selGuid.get<std::string>());
    }

    const nlohmann::json& sceneGraphJson = graphRes.at("sceneGraph");
    rootNode                             = CADacomb::GUID(sceneGraphJson.at("RootNodeId").get<std::string>());

    for (const nlohmann::json& nodeJson : sceneGraphJson.at("Nodes"))
    {
        std::string    nodeIdStr = nodeJson.at("Id").get<std::string>();
        CADacomb::GUID nodeId(nodeIdStr);

        SceneGraphNodeItem item;
        item.setNode(nodeId);
        item.setIsRoot(nodeId == rootNode);
        item.setSelected(selectedGuids.find(nodeIdStr) != selectedGuids.end());

        if (item.getIsRoot())
        {
            item.setName("Root");
            item.setAssetType("SceneRoot");
            item.setVisible(true);
        }
        else
        {
            std::unordered_map<std::string, nlohmann::json>::const_iterator it = assetByGuid.find(nodeIdStr);
            if (it != assetByGuid.end())
            {
                item.setName(it->second.at("name").get<std::string>());
                item.setAssetType(it->second.at("type").get<std::string>());
                item.setVisible(it->second.at("visible").get<bool>());
                item.setHasVisualRepresentation(it->second.at("hasVisualRepresentation").get<bool>());
            }
            else
            {
                item.setName(nodeIdStr);
                item.setAssetType("Node");
                item.setVisible(true);
            }
        }

        for (const nlohmann::json& portJson : nodeJson.at("Ports"))
        {
            std::shared_ptr<CADacomb::SceneGraph::Port> portObj = portFactory.fromJson(portJson);

            SceneGraphPortItem portItem;
            portItem.setPort(portObj->getId());
            portItem.setName(portObj->getName());
            portItem.setClassName(portObj->getClassName());
            portItem.setType(portObj->getType());
            portItem.setGender(portObj->getGender());
            portItem.setColor(toImU32(portColors.getColor(portObj->getType())));
            portItem.setMaxAttachments(portObj->getMaxAttachments());
            portItem.setMaxLinks(portObj->getMaxLinks());
            portItem.setDefaultParameters(portObj->getDefaultParameters());
            portItem.setPortObject(portObj);

            if (portObj->getGender() == CADacomb::SceneGraph::PortGender::Male)
            {
                item.getInputPorts().push_back(std::move(portItem));
            }
            else
            {
                item.getOutputPorts().push_back(std::move(portItem));
            }
        }

        nodeIndexByGuid[nodeIdStr] = nodes.size();
        nodes.push_back(std::move(item));
    }

    std::unordered_set<std::string> attachedChildren;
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

        size_t                                 parentIdx = parentIt->second;
        size_t                                 childIdx  = childIt->second;
        CADacomb::GUID                         parentPortGuid(parentPortStr);
        CADacomb::GUID                         childPortGuid(childPortStr);
        const std::vector<SceneGraphPortItem>& parentOutputs   = nodes[parentIdx].getOutputPorts();
        const std::vector<SceneGraphPortItem>& childInputs     = nodes[childIdx].getInputPorts();
        size_t                                 parentSlotIndex = parentOutputs.size();
        size_t                                 childSlotIndex  = childInputs.size();

        for (size_t i = 0; i < parentOutputs.size(); i++)
        {
            if (parentOutputs[i].getPort() == parentPortGuid)
            {
                parentSlotIndex = i;
                break;
            }
        }
        for (size_t i = 0; i < childInputs.size(); i++)
        {
            if (childInputs[i].getPort() == childPortGuid)
            {
                childSlotIndex = i;
                break;
            }
        }

        if (parentSlotIndex >= parentOutputs.size() || childSlotIndex >= childInputs.size())
        {
            continue;
        }

        CADacomb::SceneGraph::ConnectionMode mode = CADacomb::SceneGraph::connectionModeFromString(connJson.at("Mode").get<std::string>());
        attachedChildren.insert(childStr);

        SceneGraphConnectionItem connItem;
        connItem.setConnection(CADacomb::GUID(connJson.at("Id").get<std::string>()));
        connItem.setMode(mode);
        connItem.setParent(CADacomb::GUID(parentStr));
        connItem.setParentPort(parentPortGuid);
        connItem.setChild(CADacomb::GUID(childStr));
        connItem.setChildPort(childPortGuid);
        connItem.setParentNodeIndex(parentIdx);
        connItem.setParentOutputSlotIndex(parentSlotIndex);
        connItem.setChildNodeIndex(childIdx);
        connItem.setChildInputSlotIndex(childSlotIndex);
        connections.push_back(std::move(connItem));
    }

    for (SceneGraphNodeItem& nodeItem : nodes)
    {
        if (!nodeItem.getIsRoot() && attachedChildren.find(nodeItem.getNode().toString()) == attachedChildren.end())
        {
            nodeItem.setIsFree(true);
        }
    }

    lastDatabase      = &gatedDatabase;
    lastStateRevision = currentRevision;
}

const CADacomb::GUID& SceneGraphViewModel::getRootNode() const
{
    return rootNode;
}

const std::vector<SceneGraphNodeItem>& SceneGraphViewModel::getNodes() const
{
    return nodes;
}

std::vector<SceneGraphNodeItem>& SceneGraphViewModel::getNodes()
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
    std::vector<size_t> result;
    for (size_t i = 0; i < nodes.size(); i++)
    {
        if (nodes[i].getIsFree())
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

ImU32 SceneGraphViewModel::toImU32(const glm::u8vec4& color)
{
    return IM_COL32(color.r, color.g, color.b, color.a);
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
    CHECK_FALSE(model.getNodes()[model.getNodeIndex(cubeGuid)].getIsFree());
    CHECK(model.getNodes()[model.getNodeIndex(noteGuid)].getIsFree());
    CHECK(model.getFreeRootIndices().size() == 1);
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
    CHECK_FALSE(model.getNodes()[model.getNodeIndex(noteGuid)].getIsFree());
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
    CHECK_FALSE(model.getNodes()[model.getNodeIndex(rbGuid)].getIsFree());
    CHECK(model.getFreeRootIndices().empty());
}
#endif
