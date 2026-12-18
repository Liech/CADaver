#include "Windows/ProjectExplorer/SceneGraph/SceneTreeRenderer.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "Database/Port/CadaverPorts.h"
#include "Execution/GatedDatabase.h"
#include "Utility/MatrixJson.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <algorithm>
#include <cctype>
#include <nlohmann/json.hpp>

SceneTreeRenderer::SceneTreeRenderer() {}

SceneTreeRenderer::~SceneTreeRenderer() {}

void SceneTreeRenderer::render(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model)
{
    pruneStaleCards(model);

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
                renderNodeCard(gatedDatabase, windows, model, childIndex, CADacomb::GUID(), activePath);
                ImGui::Spacing();
            }

            for (size_t freeIndex : freeRoots)
            {
                renderNodeCard(gatedDatabase, windows, model, freeIndex, CADacomb::GUID(), activePath);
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

void SceneTreeRenderer::pruneStaleCards(const SceneGraphViewModel& model)
{
    for (std::unordered_map<std::string, std::unique_ptr<AssetCard>>::iterator it = cards.begin(); it != cards.end();)
    {
        if (!model.hasNode(CADacomb::GUID(it->first)))
        {
            cardAssetTypes.erase(it->first);
            it = cards.erase(it);
        }
        else
        {
            it++;
        }
    }
}

AssetCard& SceneTreeRenderer::getOrCreateCard(GatedDatabase& gatedDatabase, const CADacomb::GUID& nodeId)
{
    std::string    nodeIdStr = nodeId.toString();
    nlohmann::json infoRes   = gatedDatabase
                                 .execute({
                                   {      "type", "GetAssetInfo" },
                                   {   "version",              1 },
                                   { "assetGuid",      nodeIdStr }
    })
                                 .toJson();
    std::string    assetType = infoRes.at("type").get<std::string>() == "GetAssetInfo" ? infoRes.at("assetType").get<std::string>() : "Node";

    std::unordered_map<std::string, std::unique_ptr<AssetCard>>::iterator it = cards.find(nodeIdStr);
    if (it == cards.end() || cardAssetTypes[nodeIdStr] != assetType)
    {
        cards[nodeIdStr]          = cardFactory.getCard(assetType, nodeId, gatedDatabase);
        cardAssetTypes[nodeIdStr] = assetType;
    }

    return *cards[nodeIdStr];
}

void SceneTreeRenderer::renderNodeCard(GatedDatabase&              gatedDatabase,
                                       Windows&                    windows,
                                       const SceneGraphViewModel&  model,
                                       size_t                      nodeIndex,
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
        if (!matchesFilterRecursive(gatedDatabase, model, nodeIndex, filterVisited))
        {
            return;
        }
    }

    activePath.insert(nodeIndex);

    const CADacomb::GUID& nodeId    = model.getNodes()[nodeIndex];
    std::string           nodeIdStr = nodeId.toString();

    std::vector<const SceneGraphConnectionItem*> attachConns;
    std::vector<const SceneGraphConnectionItem*> linkConns;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getParent() == nodeId)
        {
            if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
            {
                attachConns.push_back(&conn);
            }
            else
            {
                linkConns.push_back(&conn);
            }
        }
    }

    bool hasSubtree = !attachConns.empty() || !linkConns.empty();
    bool isExpanded = collapsedNodes.find(nodeIdStr) == collapsedNodes.end();

    float buttonSize = ImGui::GetTextLineHeight();
    float treeIndent = buttonSize + 4.0f;

    if (!disconnectLinkId.isEmpty())
    {
        ImGui::PushID(disconnectLinkId.toString().c_str());
    }

    if (!disconnectLinkId.isEmpty() && !hasSubtree)
    {
        if (SvgIconRenderer::getInstance().renderUnlinkButton("##Unlink_" + disconnectLinkId.toString()))
        {
            gatedDatabase.execute({
              {       "type",           "DisconnectPorts" },
              {    "version",                           1 },
              { "connection", disconnectLinkId.toString() }
            });
        }
        ImGui::SameLine(0.0f, 4.0f);
    }
    else
    {
        if (SvgIconRenderer::getInstance().renderCollapseButton("##Collapse_" + nodeIdStr, isExpanded, hasSubtree))
        {
            if (isExpanded)
            {
                collapsedNodes.insert(nodeIdStr);
            }
            else
            {
                collapsedNodes.erase(nodeIdStr);
            }
            isExpanded = !isExpanded;
        }
        ImGui::SameLine(0.0f, 4.0f);
    }

    AssetCard& card = getOrCreateCard(gatedDatabase, nodeId);
    card.render(windows);

    if (hasSubtree && isExpanded)
    {
        ImVec2 railStart = ImGui::GetCursorScreenPos();
        ImGui::Indent(treeIndent);

        for (const SceneGraphConnectionItem* conn : linkConns)
        {
            renderNodeCard(gatedDatabase, windows, model, conn->getChildNodeIndex(), conn->getConnection(), activePath);
        }

        for (const SceneGraphConnectionItem* conn : attachConns)
        {
            renderNodeCard(gatedDatabase, windows, model, conn->getChildNodeIndex(), CADacomb::GUID(), activePath);
        }

        ImGui::Unindent(treeIndent);
        ImVec2 afterSubtree = ImGui::GetCursorScreenPos();
        float  railHeight   = afterSubtree.y - railStart.y - ImGui::GetStyle().ItemSpacing.y;
        if (railHeight > 4.0f)
        {
            ImGui::SetCursorScreenPos(railStart);
            bool railClicked = ImGui::InvisibleButton(("##CollapseRail_" + nodeIdStr).c_str(), ImVec2(buttonSize, railHeight));
            bool railHovered = ImGui::IsItemHovered();

            ImDrawList* draw    = ImGui::GetWindowDrawList();
            float       lineX   = railStart.x + buttonSize * 0.5f;
            ImU32       railCol = railHovered ? IM_COL32(215, 230, 250, 255) : IM_COL32(105, 115, 132, 175);
            float       thick   = railHovered ? 2.5f : 2.0f;
            draw->AddLine(ImVec2(lineX, railStart.y + 2.0f), ImVec2(lineX, railStart.y + railHeight - 2.0f), railCol, thick);

            if (railClicked)
            {
                collapsedNodes.insert(nodeIdStr);
            }

            ImGui::SetCursorScreenPos(afterSubtree);
            ImGui::Dummy(ImVec2(0.0f, 0.0f));
        }
    }

    if (!disconnectLinkId.isEmpty())
    {
        ImGui::PopID();
    }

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
            nlohmann::json portsRes = gatedDatabase
                                        .execute({
                                          {    "type",                 "GetNodePorts" },
                                          { "version",                              1 },
                                          {    "node", model.getRootNode().toString() }
            })
                                        .toJson();
            if (portsRes.at("type").get<std::string>() == "GetNodePorts" && !portsRes.at("ports").empty())
            {
                CADacomb::SceneGraph::PortFactory           portFactory = CadaverPorts::createPortFactory();
                std::shared_ptr<CADacomb::SceneGraph::Port> rootPort    = portFactory.fromJson(portsRes.at("ports")[0]);
                std::unique_ptr<PortTag>                    tag         = PortTagFactory::getInstance().getTag(rootPort, gatedDatabase);
                gatedDatabase.execute({
                  {    "type",          "ConnectNodeToPort" },
                  { "version",                            1 },
                  {    "port", rootPort->getId().toString() },
                  {    "node",         draggedId.toString() },
                  {    "mode",          tag->getModeLabel() }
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
                    nlohmann::json portsRes = gatedDatabase
                                                .execute({
                                                  {    "type",                 "GetNodePorts" },
                                                  { "version",                              1 },
                                                  {    "node", model.getRootNode().toString() }
                    })
                                                .toJson();
                    if (portsRes.at("type").get<std::string>() == "GetNodePorts" && !portsRes.at("ports").empty())
                    {
                        std::string    rootPortId = portsRes.at("ports")[0].at("Id").get<std::string>();
                        nlohmann::json attachRes  = gatedDatabase
                                                      .execute({
                                                        {    "type", "ConnectNodeToPort" },
                                                        { "version",                   1 },
                                                        {    "port",          rootPortId },
                                                        {    "node",   nodeId.toString() },
                                                        {    "mode",            "Attach" }
                        })
                                                      .toJson();
                        if (attachRes.value("type", std::string()) != "ConnectNodeToPort")
                        {
                            gatedDatabase.execute({
                              {       "type",               "DisconnectPorts" },
                              {    "version",                               1 },
                              { "connection", conn.getConnection().toString() }
                            });
                        }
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

    if (const ImGuiPayload* portPayload = ImGui::AcceptDragDropPayload("SCENEGRAPH_PORT"))
    {
        std::string raw(static_cast<const char*>(portPayload->Data));
        size_t      sep = raw.find('|');
        if (sep != std::string::npos)
        {
            CADacomb::GUID draggedNodeId(raw.substr(0, sep));
            detachNode(gatedDatabase, model, draggedNodeId);
        }
    }

    ImGui::EndDragDropTarget();
}

bool SceneTreeRenderer::matchesFilterRecursive(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited) const
{
    if (visited.find(nodeIndex) != visited.end())
    {
        return false;
    }
    visited.insert(nodeIndex);

    const CADacomb::GUID& nodeId = model.getNodes()[nodeIndex];
    if (matchesFilter(gatedDatabase, nodeId))
    {
        return true;
    }

    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getParent() == nodeId && matchesFilterRecursive(gatedDatabase, model, conn.getChildNodeIndex(), visited))
        {
            return true;
        }
    }
    return false;
}

bool SceneTreeRenderer::matchesFilter(GatedDatabase& gatedDatabase, const CADacomb::GUID& nodeId) const
{
    if (filter.empty())
    {
        return true;
    }

    nlohmann::json infoRes   = gatedDatabase
                                 .execute({
                                   {      "type",    "GetAssetInfo" },
                                   {   "version",                 1 },
                                   { "assetGuid", nodeId.toString() }
    })
                                 .toJson();
    std::string    lowerName = infoRes.at("type").get<std::string>() == "GetAssetInfo" ? infoRes.at("assetName").get<std::string>() : nodeId.toString();
    std::string    lowerType = infoRes.at("type").get<std::string>() == "GetAssetInfo" ? infoRes.at("assetType").get<std::string>() : "Node";

    std::string lowerFilter = filter;
    std::transform(lowerFilter.begin(), lowerFilter.end(), lowerFilter.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(lowerType.begin(), lowerType.end(), lowerType.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return lowerName.find(lowerFilter) != std::string::npos || lowerType.find(lowerFilter) != std::string::npos;
}
