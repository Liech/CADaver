#include "Windows/ProjectExplorer/AssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortTagRenderer.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <string>
#include <vector>

AssetCard::AssetCard() {}

AssetCard::~AssetCard() {}

void AssetCard::render(GatedDatabase&                                                               gatedDatabase,
                       Windows&                                                                     windows,
                       const SceneGraphViewModel&                                                   model,
                       size_t                                                                       nodeIndex,
                       ImU32                                                                        borderColor,
                       const CADacomb::GUID&                                                        disconnectLinkId,
                       SvgIconRenderer&                                                             iconRenderer,
                       const PortTagRenderer&                                                       portTagRenderer,
                       std::unordered_set<std::string>&                                             collapsedNodes,
                       const std::function<void(const CADacomb::GUID&)>&                            onRightClick,
                       const std::function<void(const CADacomb::GUID&, const SceneGraphNodeItem&)>& onDropOnNode,
                       const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnOutputPort,
                       const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnInputPort,
                       const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClickOutputPort,
                       const std::function<void(size_t, ImU32, const CADacomb::GUID&)>&             onRenderChildCard) const
{
    const SceneGraphNodeItem& node      = model.getNodes()[nodeIndex];
    std::string               nodeIdStr = node.getNode().toString();

    std::vector<const SceneGraphConnectionItem*> attachConns;
    std::vector<const SceneGraphConnectionItem*> linkConns;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getParent() == node.getNode())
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

    ImU32 cardBg     = node.getSelected() ? IM_COL32(36, 52, 74, 240) : IM_COL32(18, 20, 24, 235);
    ImU32 cardBorder = node.getSelected() ? IM_COL32(110, 175, 255, 255) : borderColor;
    float borderSize = (borderColor != IM_COL32(60, 65, 75, 220) || node.getSelected()) ? 1.6f : 1.0f;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, cardBg);
    ImGui::PushStyleColor(ImGuiCol_Border, cardBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, borderSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));

    std::string     cardId     = "##AssetCard_" + nodeIdStr + "_" + disconnectLinkId.toString();
    ImGuiChildFlags childFlags = ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders;
    if (ImGui::BeginChild(cardId.c_str(), ImVec2(0.0f, 0.0f), childFlags, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
    {
        if (hasSubtree)
        {
            if (iconRenderer.renderCollapseButton("##Collapse_" + nodeIdStr, isExpanded, true))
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

        if (!node.getIsRoot() && node.getHasVisualRepresentation())
        {
            if (iconRenderer.renderVisibilityButton("##Vis_" + nodeIdStr, node.getVisible()))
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
            ImGui::SameLine(0.0f, 5.0f);
        }

        bool  isDimmed  = node.getHasVisualRepresentation() && !node.getVisible();
        ImU32 iconColor = isDimmed ? IM_COL32(125, 130, 140, 180) : IM_COL32(235, 240, 248, 255);
        iconRenderer.renderIcon(node.getAssetType(), ImGui::GetTextLineHeight(), iconColor);
        ImGui::SameLine(0.0f, 6.0f);

        float nameStartX = ImGui::GetCursorPosX();

        bool pushedDim = isDimmed;
        if (pushedDim)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        }

        float nameWidth = ImGui::GetContentRegionAvail().x;
        if (!disconnectLinkId.isEmpty())
        {
            nameWidth -= 24.0f;
        }
        std::string nameLabel = node.getName() + "##Name_" + nodeIdStr + "_" + disconnectLinkId.toString();
        if (ImGui::Selectable(nameLabel.c_str(), node.getSelected(), ImGuiSelectableFlags_AllowDoubleClick, ImVec2(nameWidth > 20.0f ? nameWidth : 20.0f, 0.0f)))
        {
            if (!node.getIsRoot())
            {
                const ImGuiIO& io = ImGui::GetIO();
                gatedDatabase.execute({
                  {       "type",                                             "SelectAsset" },
                  {    "version",                                                         1 },
                  {  "assetGuid",                                                 nodeIdStr },
                  {       "mode", io.KeyCtrl ? "Remove" : (io.KeyShift ? "Add" : "Replace") },
                  { "subObjects",                                                   nullptr }
                });

                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    onDoubleClick(gatedDatabase, windows, node);
                }
            }
        }

        if (pushedDim)
        {
            ImGui::PopStyleColor();
        }

        if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && onRightClick)
        {
            onRightClick(node.getNode());
        }

        if (!node.getIsRoot() && ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
        {
            ImGui::SetDragDropPayload("SCENEGRAPH_NODE", nodeIdStr.c_str(), nodeIdStr.size() + 1);
            ImGui::TextUnformatted(node.getName().c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
            {
                CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
                if (draggedId != node.getNode() && onDropOnNode)
                {
                    onDropOnNode(draggedId, node);
                }
            }
            ImGui::EndDragDropTarget();
        }

        if (!disconnectLinkId.isEmpty())
        {
            ImGui::SameLine();
            if (iconRenderer.renderUnlinkButton("##Unlink_" + disconnectLinkId.toString()))
            {
                gatedDatabase.execute({
                  {       "type",           "DisconnectPorts" },
                  {    "version",                           1 },
                  { "connection", disconnectLinkId.toString() }
                });
            }
        }

        renderCustomBody(gatedDatabase, node);

        float availWidth = ImGui::GetContentRegionAvail().x - (nameStartX - ImGui::GetCursorPosX());
        portTagRenderer.render(model, node, nameStartX, availWidth, iconRenderer, onDropOnOutputPort, onDropOnInputPort, onClickOutputPort);

        if (hasSubtree && isExpanded)
        {
            ImGui::Spacing();
            ImVec2 railStart = ImGui::GetCursorScreenPos();
            ImGui::Indent(14.0f);

            for (const SceneGraphConnectionItem* conn : attachConns)
            {
                ImU32 portCol = findPortColor(node, conn->getParentPort());
                onRenderChildCard(conn->getChildNodeIndex(), portCol, CADacomb::GUID());
            }

            for (const SceneGraphConnectionItem* conn : linkConns)
            {
                ImU32 portCol = findPortColor(node, conn->getParentPort());
                onRenderChildCard(conn->getChildNodeIndex(), portCol, conn->getConnection());
            }

            ImGui::Unindent(14.0f);
            ImVec2 afterSubtree = ImGui::GetCursorScreenPos();
            float  railHeight   = afterSubtree.y - railStart.y - ImGui::GetStyle().ItemSpacing.y;
            if (railHeight > 4.0f)
            {
                ImGui::SetCursorScreenPos(railStart);
                bool railClicked = ImGui::InvisibleButton(("##CollapseRail_" + nodeIdStr).c_str(), ImVec2(10.0f, railHeight));
                bool railHovered = ImGui::IsItemHovered();

                ImDrawList* draw    = ImGui::GetWindowDrawList();
                float       lineX   = railStart.x + 4.0f;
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
    }
    ImGui::EndChild();

    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

bool AssetCard::renderContextMenu(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const
{
    return false;
}

void AssetCard::renderContextMenuItems(GatedDatabase&, Windows&, const SceneGraphViewModel&, const SceneGraphNodeItem&) const {}

void AssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

void AssetCard::renderCustomBody(GatedDatabase&, const SceneGraphNodeItem&) const {}

ImU32 AssetCard::findPortColor(const SceneGraphNodeItem& node, const CADacomb::GUID& portId) const
{
    for (const SceneGraphPortItem& port : node.getOutputPorts())
    {
        if (port.getPort() == portId)
        {
            return port.getColor();
        }
    }
    for (const SceneGraphPortItem& port : node.getInputPorts())
    {
        if (port.getPort() == portId)
        {
            return port.getColor();
        }
    }
    return IM_COL32(128, 128, 128, 255);
}
