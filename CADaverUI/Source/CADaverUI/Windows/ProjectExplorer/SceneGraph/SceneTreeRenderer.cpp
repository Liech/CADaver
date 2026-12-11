#include "Windows/ProjectExplorer/SceneGraph/SceneTreeRenderer.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"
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

    const SceneGraphNodeItem&  node = model.getNodes()[nodeIndex];
    std::unique_ptr<AssetCard> card = cardFactory.getCard(node.getAssetType(), node.getNode(), gatedDatabase);

    card->render(
      gatedDatabase,
      windows,
      model,
      nodeIndex,
      borderColor,
      disconnectLinkId,
      iconRenderer,
      collapsedNodes,
      [this](const CADacomb::GUID& clickedId)
      {
          rightClickNode = clickedId;
          hasRightClick  = true;
      },
      [this, &gatedDatabase, &model](const CADacomb::GUID& draggedId, const SceneGraphNodeItem& targetNode) { handleDropOnNode(gatedDatabase, model, draggedId, targetNode); },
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
                const SceneGraphPortItem& rootPort = rootNode.getOutputPorts()[0];
                std::unique_ptr<PortTag>  tag      = PortTagFactory::getInstance().getTag(rootPort.getPortObject(), gatedDatabase);
                gatedDatabase.execute({
                  {    "type",           "ConnectNodeToPort" },
                  { "version",                             1 },
                  {    "port", rootPort.getPort().toString() },
                  {    "node",          draggedId.toString() },
                  {    "mode",           tag->getModeLabel() }
                });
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
                std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(targetPort.getPortObject(), gatedDatabase);
                gatedDatabase.execute({
                  {    "type",             "ConnectNodeToPort" },
                  { "version",                               1 },
                  {    "port", targetPort.getPort().toString() },
                  {    "node",        draggedNodeId.toString() },
                  {    "mode",             tag->getModeLabel() }
                });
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
                std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(targetPort.getPortObject(), gatedDatabase);
                gatedDatabase.execute({
                  {    "type",             "ConnectNodeToPort" },
                  { "version",                               1 },
                  {    "port", targetPort.getPort().toString() },
                  {    "node",        draggedNodeId.toString() },
                  {    "mode",             tag->getModeLabel() }
                });
                return;
            }
        }
    }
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
