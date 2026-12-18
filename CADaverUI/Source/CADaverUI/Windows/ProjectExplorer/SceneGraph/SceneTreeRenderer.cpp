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
#include <cmath>
#include <cstdint>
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
        renderedCardRects.clear();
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
            std::unordered_set<size_t> linkedChildren;
            for (const SceneGraphConnectionItem& conn : model.getConnections())
            {
                if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
                {
                    linkedChildren.insert(conn.getChildNodeIndex());
                }
            }

            std::unordered_set<size_t> activePath;
            std::unordered_set<size_t> renderedNodes;

            for (size_t childIndex : rootChildren)
            {
                if (linkedChildren.find(childIndex) == linkedChildren.end())
                {
                    renderNodeCard(gatedDatabase, windows, model, childIndex, CADacomb::GUID(), activePath, renderedNodes);
                    ImGui::Spacing();
                }
            }

            for (size_t childIndex : rootChildren)
            {
                if (renderedNodes.find(childIndex) == renderedNodes.end())
                {
                    renderNodeCard(gatedDatabase, windows, model, childIndex, CADacomb::GUID(), activePath, renderedNodes);
                    ImGui::Spacing();
                }
            }

            for (size_t freeIndex : freeRoots)
            {
                renderNodeCard(gatedDatabase, windows, model, freeIndex, CADacomb::GUID(), activePath, renderedNodes);
                ImGui::Spacing();
            }

            renderDuplicateIndicators();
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
                                       std::unordered_set<size_t>& activePath,
                                       std::unordered_set<size_t>& renderedNodes)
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
    renderedNodes.insert(nodeIndex);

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

    ImVec2 cardMin = ImGui::GetItemRectMin();
    ImVec2 cardMax = ImGui::GetItemRectMax();
    bool   cardHov = ImGui::IsMouseHoveringRect(cardMin, cardMax);
    renderedCardRects[nodeIdStr].push_back({ cardMin, cardMax, cardHov });

    if (hasSubtree && isExpanded)
    {
        ImVec2 railStart = ImGui::GetCursorScreenPos();
        ImGui::Indent(treeIndent);

        for (const SceneGraphConnectionItem* conn : linkConns)
        {
            renderNodeCard(gatedDatabase, windows, model, conn->getChildNodeIndex(), conn->getConnection(), activePath, renderedNodes);
        }

        for (const SceneGraphConnectionItem* conn : attachConns)
        {
            renderNodeCard(gatedDatabase, windows, model, conn->getChildNodeIndex(), CADacomb::GUID(), activePath, renderedNodes);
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

void SceneTreeRenderer::renderDuplicateIndicators() const
{
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (!draw)
    {
        return;
    }

    for (const auto& [guidStr, instances] : renderedCardRects)
    {
        if (instances.size() < 2)
        {
            continue;
        }

        uint64_t hash = 14695981039346656037ULL;
        for (unsigned char c : guidStr)
        {
            hash ^= static_cast<uint64_t>(c);
            hash *= 1099511628211ULL;
        }

        float hue = static_cast<float>(hash % 360ULL) / 360.0f;
        float r   = 0.0f;
        float g   = 0.0f;
        float b   = 0.0f;
        ImGui::ColorConvertHSVtoRGB(hue, 0.72f, 0.95f, r, g, b);
        ImU32 badgeCol  = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 1.0f));
        ImU32 borderCol = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 0.85f));
        ImU32 lineCol   = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 0.75f));
        ImU32 bgCol     = IM_COL32(22, 26, 32, 220);

        bool anyHovered = false;
        for (const CardInstanceRect& inst : instances)
        {
            if (inst.hovered)
            {
                anyHovered = true;
                break;
            }
        }

        constexpr float cellSize  = 4.0f;
        constexpr float gridSize  = cellSize * 3.0f;
        constexpr float pad       = 2.0f;
        constexpr float rightEdge = 8.0f;
        constexpr float topOffset = 6.0f;

        std::vector<ImVec2> anchors;
        anchors.reserve(instances.size());

        for (const CardInstanceRect& inst : instances)
        {
            float  bx = inst.max.x - rightEdge - gridSize;
            float  by = inst.min.y + topOffset;
            ImVec2 bgMin(bx - pad, by - pad);
            ImVec2 bgMax(bx + gridSize + pad, by + gridSize + pad);
            draw->AddRectFilled(bgMin, bgMax, bgCol, 3.0f);
            draw->AddRect(bgMin, bgMax, borderCol, 3.0f, 0, 1.0f);

            // 3x3 symmetric identicon pattern derived from GUID hash (6 bits -> 3 rows x 2 columns mirrored).
            uint64_t pattern = (hash >> 16) & 0x3FULL;
            if (pattern == 0ULL)
            {
                pattern = 0x15ULL;
            }
            for (int row = 0; row < 3; row++)
            {
                for (int col = 0; col < 3; col++)
                {
                    int bitCol = (col == 2) ? 0 : col;
                    int bitIdx = row * 2 + bitCol;
                    if (((pattern >> bitIdx) & 1ULL) != 0ULL)
                    {
                        ImVec2 cMin(bx + static_cast<float>(col) * cellSize, by + static_cast<float>(row) * cellSize);
                        ImVec2 cMax(cMin.x + cellSize, cMin.y + cellSize);
                        draw->AddRectFilled(cMin, cMax, badgeCol);
                    }
                }
            }

            if (ImGui::IsMouseHoveringRect(bgMin, bgMax))
            {
                anyHovered = true;
                ImGui::SetTooltip("Shared asset (%zu references in tree)", instances.size());
            }

            anchors.emplace_back(bgMax.x, (bgMin.y + bgMax.y) * 0.5f);
        }

        if (anyHovered)
        {
            for (const CardInstanceRect& inst : instances)
            {
                draw->AddRect(inst.min, inst.max, borderCol, 4.0f, 0, 1.75f);
            }

            for (size_t i = 0; i + 1 < anchors.size(); i++)
            {
                ImVec2 p0   = anchors[i];
                ImVec2 p3   = anchors[i + 1];
                float  arch = 14.0f + std::min(std::abs(p3.y - p0.y) * 0.12f, 24.0f);
                ImVec2 p1(p0.x + arch, p0.y);
                ImVec2 p2(p3.x + arch, p3.y);
                draw->AddBezierCubic(p0, p1, p2, p3, lineCol, 2.0f);
                draw->AddCircleFilled(p0, 2.5f, badgeCol);
                draw->AddCircleFilled(p3, 2.5f, badgeCol);
            }
        }
    }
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
