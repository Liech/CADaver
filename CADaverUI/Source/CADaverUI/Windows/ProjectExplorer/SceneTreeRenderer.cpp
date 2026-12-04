#include "Windows/ProjectExplorer/SceneTreeRenderer.h"

#include "CADacomb/Scene/SceneGraph/Port/MatrixPort.h"
#include "Execution/GatedDatabase.h"
#include "Utility/MatrixJson.h"
#include "Windows/ProjectExplorer/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraphViewModel.h"

#include <algorithm>
#include <cctype>
#include <nlohmann/json.hpp>

SceneTreeRenderer::SceneTreeRenderer() {}

SceneTreeRenderer::~SceneTreeRenderer() {}

void SceneTreeRenderer::render(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model)
{
    if (ImGui::CollapsingHeader("Scene", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (model.hasNode(model.getRootNode()))
        {
            std::unordered_set<size_t> visited;
            renderNodeSubtree(gatedDatabase, model, model.getNodeIndex(model.getRootNode()), visited);
        }
    }

    ImGui::Spacing();

    std::vector<size_t> freeRoots = model.getFreeRootIndices();
    std::string         freeTitle = "Unattached (" + std::to_string(freeRoots.size()) + ")###UnattachedHeader";
    bool                freeOpen  = ImGui::CollapsingHeader(freeTitle.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
    handleDetachDropTarget(gatedDatabase, model);

    if (freeOpen)
    {
        if (freeRoots.empty())
        {
            ImGui::Indent();
            ImGui::TextDisabled("Drop an asset here to detach");
            ImGui::Unindent();
        }
        else
        {
            std::unordered_set<size_t> visited;
            for (size_t freeIndex : freeRoots)
            {
                renderNodeSubtree(gatedDatabase, model, freeIndex, visited);
            }
        }
    }
}

bool SceneTreeRenderer::getShowPorts() const
{
    return showPorts;
}

void SceneTreeRenderer::setShowPorts(bool showPorts)
{
    this->showPorts = showPorts;
}

CADacomb::SceneGraph::ConnectionMode SceneTreeRenderer::getConnectMode() const
{
    return connectMode;
}

void SceneTreeRenderer::setConnectMode(CADacomb::SceneGraph::ConnectionMode connectMode)
{
    this->connectMode = connectMode;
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

void SceneTreeRenderer::renderNodeSubtree(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited)
{
    if (visited.find(nodeIndex) != visited.end())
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

    visited.insert(nodeIndex);

    const SceneGraphNodeItem& node      = model.getNodes()[nodeIndex];
    std::vector<size_t>       children  = model.getAttachedChildren(nodeIndex);
    bool                      hasPorts  = showPorts && (!node.getInputPorts().empty() || !node.getOutputPorts().empty());
    bool                      isLeaf    = children.empty() && !hasPorts;
    std::string               nodeIdStr = node.getNode().toString();

    if (!node.getIsRoot())
    {
        std::string eyeBtnId = "##Vis_" + nodeIdStr;
        if (renderVisibilityButton(eyeBtnId, node.getVisible()))
        {
            bool recursive = ImGui::GetIO().KeyShift;
            gatedDatabase.execute({
              {      "type", "SetAssetVisibility" },
              {   "version",                    1 },
              { "assetGuid",            nodeIdStr },
              {   "visible",   !node.getVisible() },
              { "recursive",            recursive }
            });
        }
        ImGui::SameLine();
    }

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (node.getIsRoot())
    {
        flags |= ImGuiTreeNodeFlags_DefaultOpen;
    }
    if (node.getSelected())
    {
        flags |= ImGuiTreeNodeFlags_Selected;
    }
    if (isLeaf)
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }

    std::string label = node.getName();
    if (!node.getIsRoot())
    {
        label += " [" + node.getAssetType() + "]";
    }
    label += "##Node_" + nodeIdStr;

    bool pushedDim = !node.getVisible();
    if (pushedDim)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    }

    bool nodeOpen = ImGui::TreeNodeEx(label.c_str(), flags);

    if (pushedDim)
    {
        ImGui::PopStyleColor();
    }

    if (!node.getIsRoot() && ImGui::IsItemClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
    {
        gatedDatabase.execute({
          {      "type", "SelectAsset" },
          {   "version",             1 },
          { "assetGuid",     nodeIdStr }
        });
    }

    if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
    {
        rightClickNode = node.getNode();
        hasRightClick  = true;
    }

    if (!node.getIsRoot() && ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
    {
        ImGui::SetDragDropPayload("SCENEGRAPH_NODE", nodeIdStr.c_str(), nodeIdStr.size() + 1);
        std::string modeTag = CADacomb::SceneGraph::toString(connectMode);
        ImGui::TextUnformatted((modeTag + ": " + node.getName()).c_str());
        ImGui::EndDragDropSource();
    }

    handleNodeDropTarget(gatedDatabase, model, node);

    if (!isLeaf && nodeOpen)
    {
        if (showPorts)
        {
            renderNodePorts(gatedDatabase, model, nodeIndex, visited);
        }
        else
        {
            for (size_t childIndex : children)
            {
                renderNodeSubtree(gatedDatabase, model, childIndex, visited);
            }
        }
        ImGui::TreePop();
    }
}

void SceneTreeRenderer::renderNodePorts(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited)
{
    const SceneGraphNodeItem& node = model.getNodes()[nodeIndex];

    for (const SceneGraphPortItem& port : node.getOutputPorts())
    {
        std::vector<const SceneGraphConnectionItem*> portAttachConns;
        std::vector<const SceneGraphConnectionItem*> portLinkConns;
        for (const SceneGraphConnectionItem& conn : model.getConnections())
        {
            if (conn.getParent() == node.getNode() && conn.getParentPort() == port.getPort())
            {
                if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
                {
                    portAttachConns.push_back(&conn);
                }
                else
                {
                    portLinkConns.push_back(&conn);
                }
            }
        }

        bool isLeaf = portAttachConns.empty() && portLinkConns.empty();
        drawPortDot(port.getColor(), true);
        ImGui::SameLine();

        ImGuiTreeNodeFlags portFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
        if (isLeaf)
        {
            portFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        }

        std::string portLabel = port.getName() + " (" + port.getType() + ")##OutPort_" + port.getPort().toString();
        bool        portOpen  = ImGui::TreeNodeEx(portLabel.c_str(), portFlags);
        handleOutputPortDropTarget(gatedDatabase, model, node, port);

        if (!isLeaf && portOpen)
        {
            for (const SceneGraphConnectionItem* conn : portAttachConns)
            {
                renderNodeSubtree(gatedDatabase, model, conn->getChildNodeIndex(), visited);
            }
            for (const SceneGraphConnectionItem* conn : portLinkConns)
            {
                const SceneGraphNodeItem& linkedChild = model.getNodes()[conn->getChildNodeIndex()];
                std::string               btnId       = "x##DelLink_" + conn->getConnection().toString();
                if (ImGui::SmallButton(btnId.c_str()))
                {
                    gatedDatabase.execute({
                      {       "type",                "DisconnectPorts" },
                      {    "version",                                1 },
                      { "connection", conn->getConnection().toString() }
                    });
                }
                ImGui::SameLine();
                std::string linkLabel = "Link -> " + linkedChild.getName() + " [" + linkedChild.getAssetType() + "]##LinkItem_" + conn->getConnection().toString();
                if (ImGui::Selectable(linkLabel.c_str(), linkedChild.getSelected()))
                {
                    gatedDatabase.execute({
                      {      "type",                    "SelectAsset" },
                      {   "version",                                1 },
                      { "assetGuid", linkedChild.getNode().toString() }
                    });
                }
                if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
                {
                    rightClickNode = linkedChild.getNode();
                    hasRightClick  = true;
                }
                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
                {
                    std::string childIdStr = linkedChild.getNode().toString();
                    ImGui::SetDragDropPayload("SCENEGRAPH_NODE", childIdStr.c_str(), childIdStr.size() + 1);
                    ImGui::TextUnformatted(("Link: " + linkedChild.getName()).c_str());
                    ImGui::EndDragDropSource();
                }
            }
            ImGui::TreePop();
        }
    }

    for (const SceneGraphPortItem& port : node.getInputPorts())
    {
        std::vector<const SceneGraphConnectionItem*> incomingLinks;
        for (const SceneGraphConnectionItem& conn : model.getConnections())
        {
            if (conn.getChild() == node.getNode() && conn.getChildPort() == port.getPort() && conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
            {
                incomingLinks.push_back(&conn);
            }
        }

        bool isLeaf = incomingLinks.empty();
        drawPortDot(port.getColor(), false);
        ImGui::SameLine();

        ImGuiTreeNodeFlags portFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
        if (isLeaf)
        {
            portFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        }

        std::string portLabel = port.getName() + " (" + port.getType() + ")##InPort_" + port.getPort().toString();
        bool        portOpen  = ImGui::TreeNodeEx(portLabel.c_str(), portFlags);
        handleInputPortDropTarget(gatedDatabase, model, node, port);

        if (!isLeaf && portOpen)
        {
            for (const SceneGraphConnectionItem* conn : incomingLinks)
            {
                const SceneGraphNodeItem& linkedParent = model.getNodes()[conn->getParentNodeIndex()];
                std::string               btnId        = "x##DelInLink_" + conn->getConnection().toString();
                if (ImGui::SmallButton(btnId.c_str()))
                {
                    gatedDatabase.execute({
                      {       "type",                "DisconnectPorts" },
                      {    "version",                                1 },
                      { "connection", conn->getConnection().toString() }
                    });
                }
                ImGui::SameLine();
                ImGui::TextDisabled("%s", ("<- " + linkedParent.getName()).c_str());
            }
            ImGui::TreePop();
        }
    }
}

bool SceneTreeRenderer::renderVisibilityButton(const std::string& buttonId, bool isVisible)
{
    ImVec4 activeColor = isVisible ? ImVec4(0.35f, 0.75f, 0.45f, 1.0f) : ImVec4(0.45f, 0.45f, 0.48f, 0.6f);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, activeColor);
    std::string label   = (isVisible ? "O" : "-") + buttonId;
    bool        clicked = ImGui::SmallButton(label.c_str());
    ImGui::PopStyleColor(2);
    return clicked;
}

void SceneTreeRenderer::drawPortDot(ImU32 color, bool filled)
{
    ImVec2      pos    = ImGui::GetCursorScreenPos();
    float       radius = 4.5f;
    ImVec2      center(pos.x + radius + 2.0f, pos.y + ImGui::GetTextLineHeight() * 0.5f);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (filled)
    {
        draw->AddCircleFilled(center, radius, color);
    }
    else
    {
        draw->AddCircle(center, radius, color, 12, 1.5f);
    }
    ImGui::Dummy(ImVec2(radius * 2.0f + 4.0f, ImGui::GetTextLineHeight()));
}

void SceneTreeRenderer::handleNodeDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode)
{
    if (!ImGui::BeginDragDropTarget())
    {
        return;
    }

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
    {
        CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
        if (draggedId != targetNode.getNode() && model.hasNode(draggedId))
        {
            const SceneGraphNodeItem& draggedNode = model.getNodes()[model.getNodeIndex(draggedId)];

            for (const SceneGraphPortItem& targetPort : targetNode.getOutputPorts())
            {
                for (const SceneGraphPortItem& draggedPort : draggedNode.getInputPorts())
                {
                    if (targetPort.getType() == draggedPort.getType())
                    {
                        connectDraggedToOutputPort(gatedDatabase, model, draggedId, targetNode, targetPort);
                        ImGui::EndDragDropTarget();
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
                        connectDraggedToInputPort(gatedDatabase, model, draggedId, targetNode, targetPort);
                        ImGui::EndDragDropTarget();
                        return;
                    }
                }
            }
        }
    }

    ImGui::EndDragDropTarget();
}

void SceneTreeRenderer::handleOutputPortDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const SceneGraphPortItem& targetPort)
{
    if (!ImGui::BeginDragDropTarget())
    {
        return;
    }

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
    {
        CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
        if (draggedId != targetNode.getNode() && model.hasNode(draggedId))
        {
            connectDraggedToOutputPort(gatedDatabase, model, draggedId, targetNode, targetPort);
        }
    }

    ImGui::EndDragDropTarget();
}

void SceneTreeRenderer::handleInputPortDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const SceneGraphPortItem& targetPort)
{
    if (!ImGui::BeginDragDropTarget())
    {
        return;
    }

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
    {
        CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
        if (draggedId != targetNode.getNode() && model.hasNode(draggedId))
        {
            connectDraggedToInputPort(gatedDatabase, model, draggedId, targetNode, targetPort);
        }
    }

    ImGui::EndDragDropTarget();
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
        CADacomb::GUID existingAttach = model.findParentAttachment(draggedId);
        if (!existingAttach.isEmpty())
        {
            gatedDatabase.execute({
              {       "type",         "DisconnectPorts" },
              {    "version",                         1 },
              { "connection", existingAttach.toString() }
            });
        }
    }

    ImGui::EndDragDropTarget();
}

void SceneTreeRenderer::connectDraggedToOutputPort(GatedDatabase&             gatedDatabase,
                                                   const SceneGraphViewModel& model,
                                                   const CADacomb::GUID&      draggedNodeId,
                                                   const SceneGraphNodeItem&  targetNode,
                                                   const SceneGraphPortItem&  targetPort)
{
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

    CADacomb::SceneGraph::ConnectionMode effectiveMode = (targetPort.getType() == "Base") ? connectMode : CADacomb::SceneGraph::ConnectionMode::Link;

    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Attach && isAncestor(model, draggedNodeId, targetNode.getNode()))
    {
        return;
    }

    std::vector<double> parentParams = targetPort.getDefaultParameters();
    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Attach && targetPort.getClassName() == "MatrixPort")
    {
        nlohmann::json draggedTfRes = gatedDatabase
                                        .execute({
                                          {    "type",           "GetTransform" },
                                          { "version",                        1 },
                                          {    "node", draggedNodeId.toString() }
        })
                                        .toJson();
        nlohmann::json targetTfRes  = gatedDatabase
                                        .execute({
                                          {    "type",                  "GetTransform" },
                                          { "version",                               1 },
                                          {    "node", targetNode.getNode().toString() }
        })
                                        .toJson();

        if (draggedTfRes.at("type").get<std::string>() == "GetTransform" && targetTfRes.at("type").get<std::string>() == "GetTransform")
        {
            glm::dmat4 draggedWorld   = MatrixJson::fromJson(draggedTfRes.at("transform"));
            glm::dmat4 targetWorld    = MatrixJson::fromJson(targetTfRes.at("transform"));
            glm::dmat4 localTransform = glm::inverse(targetWorld) * draggedWorld;
            parentParams              = CADacomb::SceneGraph::MatrixPort::toParameters(localTransform);
        }
    }

    if (effectiveMode == CADacomb::SceneGraph::ConnectionMode::Attach)
    {
        CADacomb::GUID existingAttach = model.findParentAttachment(draggedNodeId);
        if (!existingAttach.isEmpty())
        {
            gatedDatabase.execute({
              {       "type",         "DisconnectPorts" },
              {    "version",                         1 },
              { "connection", existingAttach.toString() }
            });
        }
    }
    else if (targetPort.getType() != "Base")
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
      { "parentParameters",                       nlohmann::json(parentParams) },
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

    CADacomb::SceneGraph::ConnectionMode effectiveMode = (targetPort.getType() == "Base") ? connectMode : CADacomb::SceneGraph::ConnectionMode::Link;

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

    for (size_t childIndex : model.getAttachedChildren(nodeIndex))
    {
        if (matchesFilterRecursive(model, childIndex, visited))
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

    std::string needle = filter;
    std::transform(needle.begin(), needle.end(), needle.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    std::string haystack = node.getName() + " " + node.getAssetType();
    std::transform(haystack.begin(), haystack.end(), haystack.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return haystack.find(needle) != std::string::npos;
}

bool SceneTreeRenderer::isAncestor(const SceneGraphViewModel& model, const CADacomb::GUID& potentialAncestorId, const CADacomb::GUID& nodeId) const
{
    if (!model.hasNode(potentialAncestorId))
    {
        return false;
    }

    std::vector<size_t>        stack = { model.getNodeIndex(potentialAncestorId) };
    std::unordered_set<size_t> visited;
    while (!stack.empty())
    {
        size_t current = stack.back();
        stack.pop_back();
        if (visited.find(current) != visited.end())
        {
            continue;
        }
        visited.insert(current);

        if (model.getNodes()[current].getNode() == nodeId)
        {
            return true;
        }

        for (size_t childIndex : model.getAttachedChildren(current))
        {
            stack.push_back(childIndex);
        }
    }

    return false;
}
