#include "Windows/ProjectExplorer/SceneGraph/SceneTreeRenderer.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Utility/MatrixJson.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"

#include <algorithm>
#include <cctype>
#include <nlohmann/json.hpp>

SceneTreeRenderer::SceneTreeRenderer() {}

SceneTreeRenderer::~SceneTreeRenderer() {}

void SceneTreeRenderer::render(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model)
{
    bool sceneOpen = ImGui::CollapsingHeader("Scene", ImGuiTreeNodeFlags_DefaultOpen);
    handleSceneHeaderDropTarget(gatedDatabase, model);

    if (sceneOpen && model.hasNode(model.getRootNode()))
    {
        size_t              rootIndex    = model.getNodeIndex(model.getRootNode());
        std::vector<size_t> rootChildren = model.getAttachedChildren(rootIndex);
        std::vector<size_t> freeRoots    = model.getFreeRootIndices();

        if (rootChildren.empty() && freeRoots.empty())
        {
            ImGui::Indent();
            ImGui::TextDisabled("No assets in scene");
            ImGui::Unindent();
        }
        else
        {
            std::unordered_set<size_t> activePath;
            for (size_t childIndex : rootChildren)
            {
                renderNodeCard(gatedDatabase, windows, model, childIndex, IM_COL32(60, 65, 75, 220), CADacomb::GUID(), activePath);
                ImGui::Spacing();
            }

            for (size_t freeIndex : freeRoots)
            {
                renderNodeCard(gatedDatabase, windows, model, freeIndex, IM_COL32(60, 65, 75, 220), CADacomb::GUID(), activePath);
                ImGui::Spacing();
            }
        }

        ImVec2 avail = ImGui::GetContentRegionAvail();
        float  dropW = avail.x > 40.0f ? avail.x : 40.0f;
        float  dropH = avail.y > 32.0f ? avail.y : 32.0f;
        ImGui::InvisibleButton("##SceneDropZoneTail", ImVec2(dropW, dropH));
        handleDetachDropTarget(gatedDatabase, model);
    }
}

const std::string& SceneTreeRenderer::getFilter() const
{
    return filter;
}

void SceneTreeRenderer::setFilter(const std::string& filter)
{
    this->filter = filter;
}

bool SceneTreeRenderer::consumeRightClickNode(CADacomb::GUID& outNodeId)
{
    if (!hasRightClick)
    {
        return false;
    }
    hasRightClick = false;
    outNodeId     = rightClickNode;
    return true;
}

bool SceneTreeRenderer::consumePortClick(CADacomb::GUID& outNodeId, SceneGraphPortItem& outPort)
{
    if (!hasPortClick)
    {
        return false;
    }
    hasPortClick = false;
    outNodeId    = clickedPortNode;
    outPort      = clickedPort;
    return true;
}

AssetCardFactory& SceneTreeRenderer::getCardFactory()
{
    return cardFactory;
}

const PortTagFactory& SceneTreeRenderer::getPortTagFactory() const
{
    return portTagRenderer.getTagFactory();
}

void SceneTreeRenderer::renderNodeCard(GatedDatabase&              gatedDatabase,
                                       Windows&                    windows,
                                       const SceneGraphViewModel&  model,
                                       size_t                      nodeIndex,
                                       ImU32                       borderColor,
                                       const CADacomb::GUID&       disconnectLinkId,
                                       std::unordered_set<size_t>& activePath)
{
    if (activePath.find(nodeIndex) != activePath.end())
    {
        return;
    }

    if (!filter.empty())
    {
        std::unordered_set<size_t> filterVisited;
        if (!matchesFilterRecursive(model, nodeIndex, filterVisited))
        {
            return;
        }
    }

    activePath.insert(nodeIndex);

    const SceneGraphNodeItem& node = model.getNodes()[nodeIndex];
    const AssetCard&          card = cardFactory.getCard(node.getAssetType());

    card.render(
      gatedDatabase,
      windows,
      model,
      nodeIndex,
      borderColor,
      disconnectLinkId,
      iconRenderer,
      portTagRenderer,
      collapsedNodes,
      [this](const CADacomb::GUID& clickedId)
      {
          rightClickNode = clickedId;
          hasRightClick  = true;
      },
      [this, &gatedDatabase, &model](const CADacomb::GUID& draggedId, const SceneGraphNodeItem& targetNode) { handleDropOnNode(gatedDatabase, model, draggedId, targetNode); },
      [this, &gatedDatabase, &model, &node](const CADacomb::GUID& draggedId, const SceneGraphPortItem& targetPort) { connectDraggedToOutputPort(gatedDatabase, model, draggedId, node, targetPort); },
      [this, &gatedDatabase, &model, &node](const CADacomb::GUID& draggedId, const SceneGraphPortItem& targetPort) { connectDraggedToInputPort(gatedDatabase, model, draggedId, node, targetPort); },
      [this](const CADacomb::GUID& clickedNodeId, const SceneGraphPortItem& port)
      {
          clickedPortNode = clickedNodeId;
          clickedPort     = port;
          hasPortClick    = true;
      },
      [this, &gatedDatabase, &windows, &model, &activePath](size_t childIndex, ImU32 childBorderColor, const CADacomb::GUID& childLinkId)
      { renderNodeCard(gatedDatabase, windows, model, childIndex, childBorderColor, childLinkId, activePath); });

    activePath.erase(nodeIndex);
}

void SceneTreeRenderer::handleSceneHeaderDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model)
{
    if (!ImGui::BeginDragDropTarget())
    {
        return;
    }

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
    {
        CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
        if (model.hasNode(model.getRootNode()) && model.hasNode(draggedId))
        {
            const SceneGraphNodeItem& rootNode = model.getNodes()[model.getNodeIndex(model.getRootNode())];
            if (!rootNode.getOutputPorts().empty())
            {
                connectDraggedToOutputPort(gatedDatabase, model, draggedId, rootNode, rootNode.getOutputPorts()[0]);
            }
        }
    }

    ImGui::EndDragDropTarget();
}

void SceneTreeRenderer::detachNode(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const CADacomb::GUID& nodeId) const
{
    CADacomb::GUID existingAttach = model.findParentAttachment(nodeId);
    if (!existingAttach.isEmpty())
    {
        for (const SceneGraphConnectionItem& conn : model.getConnections())
        {
            if (conn.getConnection() == existingAttach)
            {
                if (conn.getParent() != model.getRootNode() && model.hasNode(model.getRootNode()))
                {
                    const SceneGraphNodeItem& rootNode = model.getNodes()[model.getNodeIndex(model.getRootNode())];
                    if (!rootNode.getOutputPorts().empty())
                    {
                        const SceneGraphPortItem& rootPort = rootNode.getOutputPorts()[0];
                        gatedDatabase.execute({
                          {                   "type",                 "ConnectPorts" },
                          {                "version",                              1 },
                          {                   "mode",                       "Attach" },
                          {                 "parent",  rootNode.getNode().toString() },
                          {             "parentPort",  rootPort.getPort().toString() },
                          {       "parentParameters",        nlohmann::json::array() },
                          {                  "child",              nodeId.toString() },
                          {              "childPort", conn.getChildPort().toString() },
                          {        "childParameters",        nlohmann::json::array() },
                          { "preserveWorldTransform",                           true }
                        });
                    }
                }
                return;
            }
        }
        return;
    }

    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn.getChild() == nodeId)
        {
            gatedDatabase.execute({
              {       "type",               "DisconnectPorts" },
              {    "version",                               1 },
              { "connection", conn.getConnection().toString() }
            });
        }
    }
}

void SceneTreeRenderer::handleDetachDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model)
{
    if (!ImGui::BeginDragDropTarget())
    {
        return;
    }

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
    {
        CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
        detachNode(gatedDatabase, model, draggedId);
    }

    ImGui::EndDragDropTarget();
}

void SceneTreeRenderer::handleDropOnNode(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const CADacomb::GUID& draggedNodeId, const SceneGraphNodeItem& targetNode)
{
    if (!model.hasNode(draggedNodeId))
    {
        return;
    }

    const SceneGraphNodeItem& draggedNode = model.getNodes()[model.getNodeIndex(draggedNodeId)];

    for (const SceneGraphPortItem& targetPort : targetNode.getOutputPorts())
    {
        for (const SceneGraphPortItem& draggedPort : draggedNode.getInputPorts())
        {
            if (targetPort.getType() == draggedPort.getType())
            {
                connectDraggedToOutputPort(gatedDatabase, model, draggedNodeId, targetNode, targetPort);
                return;
            }
        }
    }

    for (const SceneGraphPortItem& targetPort : targetNode.getInputPorts())
    {
        for (const SceneGraphPortItem& draggedPort : draggedNode.getOutputPorts())
        {
            if (targetPort.getType() == draggedPort.getType())
            {
                connectDraggedToInputPort(gatedDatabase, model, draggedNodeId, targetNode, targetPort);
                return;
            }
        }
    }
}

void SceneTreeRenderer::connectDraggedToOutputPort(GatedDatabase&             gatedDatabase,
                                                   const SceneGraphViewModel& model,
                                                   const CADacomb::GUID&      draggedNodeId,
                                                   const SceneGraphNodeItem&  targetNode,
                                                   const SceneGraphPortItem&  targetPort)
{
    if (!model.hasNode(draggedNodeId))
    {
        return;
    }

    const SceneGraphNodeItem& draggedNode = model.getNodes()[model.getNodeIndex(draggedNodeId)];
    const SceneGraphPortItem* chosenPort  = nullptr;

    for (const SceneGraphPortItem& inputPort : draggedNode.getInputPorts())
    {
        if (inputPort.getType() == targetPort.getType())
        {
            chosenPort = &inputPort;
            break;
        }
    }

    if (!chosenPort)
    {
        return;
    }

    std::unique_ptr<PortTag>             targetTag     = portTagRenderer.getTagFactory().getTag(targetPort.getPortObject());
    CADacomb::SceneGraph::ConnectionMode effectiveMode = targetTag->getConnectionMode();

    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Attach && isAncestor(model, draggedNodeId, targetNode.getNode()))
    {
        return;
    }

    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Attach)
    {
        gatedDatabase.execute({
          {                   "type",                                     "ConnectPorts" },
          {                "version",                                                  1 },
          {                   "mode",      CADacomb::SceneGraph::toString(effectiveMode) },
          {                 "parent",                    targetNode.getNode().toString() },
          {             "parentPort",                    targetPort.getPort().toString() },
          {       "parentParameters",  nlohmann::json(targetPort.getDefaultParameters()) },
          {                  "child",                           draggedNodeId.toString() },
          {              "childPort",                   chosenPort->getPort().toString() },
          {        "childParameters", nlohmann::json(chosenPort->getDefaultParameters()) },
          { "preserveWorldTransform",                                               true }
        });
        return;
    }

    if (targetPort.getMaxLinks() == 1)
    {
        for (const SceneGraphConnectionItem& conn : model.getConnections())
        {
            if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn.getParent() == targetNode.getNode() && conn.getParentPort() == targetPort.getPort())
            {
                gatedDatabase.execute({
                  {       "type",               "DisconnectPorts" },
                  {    "version",                               1 },
                  { "connection", conn.getConnection().toString() }
                });
            }
        }
    }

    nlohmann::json canRes = gatedDatabase
                              .execute({
                                {       "type",                             "CanConnectPorts" },
                                {    "version",                                             1 },
                                {       "mode", CADacomb::SceneGraph::toString(effectiveMode) },
                                {     "parent",               targetNode.getNode().toString() },
                                { "parentPort",               targetPort.getPort().toString() },
                                {      "child",                      draggedNodeId.toString() },
                                {  "childPort",              chosenPort->getPort().toString() }
    })
                              .toJson();

    if (canRes.at("type").get<std::string>() != "CanConnectPorts" || !canRes.at("canConnect").get<bool>())
    {
        return;
    }

    gatedDatabase.execute({
      {             "type",                                     "ConnectPorts" },
      {          "version",                                                  1 },
      {             "mode",      CADacomb::SceneGraph::toString(effectiveMode) },
      {           "parent",                    targetNode.getNode().toString() },
      {       "parentPort",                    targetPort.getPort().toString() },
      { "parentParameters",  nlohmann::json(targetPort.getDefaultParameters()) },
      {            "child",                           draggedNodeId.toString() },
      {        "childPort",                   chosenPort->getPort().toString() },
      {  "childParameters", nlohmann::json(chosenPort->getDefaultParameters()) }
    });
}

void SceneTreeRenderer::connectDraggedToInputPort(GatedDatabase&             gatedDatabase,
                                                  const SceneGraphViewModel& model,
                                                  const CADacomb::GUID&      draggedNodeId,
                                                  const SceneGraphNodeItem&  targetNode,
                                                  const SceneGraphPortItem&  targetPort)
{
    if (!model.hasNode(draggedNodeId))
    {
        return;
    }

    const SceneGraphNodeItem& draggedNode = model.getNodes()[model.getNodeIndex(draggedNodeId)];
    const SceneGraphPortItem* sourcePort  = nullptr;

    for (const SceneGraphPortItem& outputPort : draggedNode.getOutputPorts())
    {
        if (outputPort.getType() == targetPort.getType())
        {
            sourcePort = &outputPort;
            break;
        }
    }

    if (!sourcePort)
    {
        return;
    }

    std::unique_ptr<PortTag>             sourceTag     = portTagRenderer.getTagFactory().getTag(sourcePort->getPortObject());
    CADacomb::SceneGraph::ConnectionMode effectiveMode = sourceTag->getConnectionMode();

    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Attach && isAncestor(model, targetNode.getNode(), draggedNodeId))
    {
        return;
    }

    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Attach)
    {
        gatedDatabase.execute({
          {                   "type",                                     "ConnectPorts" },
          {                "version",                                                  1 },
          {                   "mode",      CADacomb::SceneGraph::toString(effectiveMode) },
          {                 "parent",                           draggedNodeId.toString() },
          {             "parentPort",                   sourcePort->getPort().toString() },
          {       "parentParameters", nlohmann::json(sourcePort->getDefaultParameters()) },
          {                  "child",                    targetNode.getNode().toString() },
          {              "childPort",                    targetPort.getPort().toString() },
          {        "childParameters",  nlohmann::json(targetPort.getDefaultParameters()) },
          { "preserveWorldTransform",                                               true }
        });
        return;
    }

    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Link)
    {
        for (const SceneGraphConnectionItem& conn : model.getConnections())
        {
            if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn.getChild() == targetNode.getNode() && conn.getChildPort() == targetPort.getPort())
            {
                gatedDatabase.execute({
                  {       "type",               "DisconnectPorts" },
                  {    "version",                               1 },
                  { "connection", conn.getConnection().toString() }
                });
            }
        }
    }

    nlohmann::json canRes = gatedDatabase
                              .execute({
                                {       "type",                             "CanConnectPorts" },
                                {    "version",                                             1 },
                                {       "mode", CADacomb::SceneGraph::toString(effectiveMode) },
                                {     "parent",                      draggedNodeId.toString() },
                                { "parentPort",              sourcePort->getPort().toString() },
                                {      "child",               targetNode.getNode().toString() },
                                {  "childPort",               targetPort.getPort().toString() }
    })
                              .toJson();

    if (canRes.at("type").get<std::string>() != "CanConnectPorts" || !canRes.at("canConnect").get<bool>())
    {
        return;
    }

    gatedDatabase.execute({
      {             "type",                                     "ConnectPorts" },
      {          "version",                                                  1 },
      {             "mode",      CADacomb::SceneGraph::toString(effectiveMode) },
      {           "parent",                           draggedNodeId.toString() },
      {       "parentPort",                   sourcePort->getPort().toString() },
      { "parentParameters", nlohmann::json(sourcePort->getDefaultParameters()) },
      {            "child",                    targetNode.getNode().toString() },
      {        "childPort",                    targetPort.getPort().toString() },
      {  "childParameters",  nlohmann::json(targetPort.getDefaultParameters()) }
    });
}

bool SceneTreeRenderer::matchesFilterRecursive(const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited) const
{
    if (visited.find(nodeIndex) != visited.end())
    {
        return false;
    }
    visited.insert(nodeIndex);

    const SceneGraphNodeItem& node = model.getNodes()[nodeIndex];
    if (matchesFilter(node))
    {
        return true;
    }

    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getParent() == node.getNode() && matchesFilterRecursive(model, conn.getChildNodeIndex(), visited))
        {
            return true;
        }
    }
    return false;
}

bool SceneTreeRenderer::matchesFilter(const SceneGraphNodeItem& node) const
{
    if (filter.empty())
    {
        return true;
    }

    std::string lowerFilter = filter;
    std::transform(lowerFilter.begin(), lowerFilter.end(), lowerFilter.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    std::string lowerName = node.getName();
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    std::string lowerType = node.getAssetType();
    std::transform(lowerType.begin(), lowerType.end(), lowerType.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return lowerName.find(lowerFilter) != std::string::npos || lowerType.find(lowerFilter) != std::string::npos;
}

bool SceneTreeRenderer::isAncestor(const SceneGraphViewModel& model, const CADacomb::GUID& potentialAncestorId, const CADacomb::GUID& nodeId) const
{
    CADacomb::GUID                  current = nodeId;
    std::unordered_set<std::string> seen;

    while (!current.isEmpty() && seen.find(current.toString()) == seen.end())
    {
        seen.insert(current.toString());
        if (current == potentialAncestorId)
        {
            return true;
        }

        CADacomb::GUID parentId;
        for (const SceneGraphConnectionItem& conn : model.getConnections())
        {
            if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && conn.getChild() == current)
            {
                parentId = conn.getParent();
                break;
            }
        }
        current = parentId;
    }
    return false;
}
