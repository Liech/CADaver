#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "Database/Port/CadaverPorts.h"
#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <limits>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

SvgIconRenderer AssetCard::titleIconRenderer;

AssetCard::AssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : assetGuid(assetGuid)
  , gatedDatabase(gatedDatabase)
{
}

AssetCard::~AssetCard() {}

const CADacomb::GUID& AssetCard::getId() const
{
    return assetGuid;
}

std::string AssetCard::getName() const
{
    nlohmann::json res = gatedDatabase
                           .execute({
                             {      "type",       "GetAssetInfo" },
                             {   "version",                    1 },
                             { "assetGuid", assetGuid.toString() }
    })
                           .toJson();
    return res.at("assetName").get<std::string>();
}

std::vector<std::unique_ptr<PortTag>> AssetCard::getPortTags() const
{
    nlohmann::json res = gatedDatabase
                           .execute({
                             {    "type",       "GetNodePorts" },
                             { "version",                    1 },
                             {    "node", assetGuid.toString() }
    })
                           .toJson();

    CADacomb::SceneGraph::PortFactory     portFactory = CadaverPorts::createPortFactory();
    std::vector<std::unique_ptr<PortTag>> tags;
    for (const nlohmann::json& portJson : res.at("ports"))
    {
        std::shared_ptr<CADacomb::SceneGraph::Port> port = portFactory.fromJson(portJson);
        tags.push_back(PortTagFactory::getInstance().getTag(port));
    }
    return tags;
}

void AssetCard::render(GatedDatabase&                                                               gatedDatabase,
                       Windows&                                                                     windows,
                       const SceneGraphViewModel&                                                   model,
                       size_t                                                                       nodeIndex,
                       ImU32                                                                        borderColor,
                       const CADacomb::GUID&                                                        disconnectLinkId,
                       SvgIconRenderer&                                                             iconRenderer,
                       std::unordered_set<std::string>&                                             collapsedNodes,
                       const std::function<void(const CADacomb::GUID&)>&                            onRightClick,
                       const std::function<void(const CADacomb::GUID&, const SceneGraphNodeItem&)>& onDropOnNode,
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

        float nameStartX = renderTitle();

        if (!node.getIsRoot() && ImGui::IsItemClicked(ImGuiMouseButton_Left))
        {
            const ImGuiIO& io = ImGui::GetIO();
            gatedDatabase.execute({
              {       "type",                                             "SelectAsset" },
              {    "version",                                                         1 },
              {  "assetGuid",                                                 nodeIdStr },
              {       "mode", io.KeyCtrl ? "Remove" : (io.KeyShift ? "Add" : "Replace") },
              { "subObjects",                                                   nullptr }
            });
        }

        if (!node.getIsRoot() && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            onDoubleClick(gatedDatabase, windows, node);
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
            ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - ImGui::GetTextLineHeight());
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
        float currentX   = 0.0f;
        bool  hasAnyPill = false;
        renderPortList(gatedDatabase, model, node, node.getOutputPorts(), true, nameStartX, availWidth, currentX, hasAnyPill, onClickOutputPort);
        renderPortList(gatedDatabase, model, node, node.getInputPorts(), false, nameStartX, availWidth, currentX, hasAnyPill, nullptr);

        if (hasSubtree && isExpanded)
        {
            ImGui::Spacing();
            ImVec2 railStart = ImGui::GetCursorScreenPos();
            ImGui::Indent(14.0f);

            for (const SceneGraphConnectionItem* conn : attachConns)
            {
                ImU32 portCol = IM_COL32(128, 128, 128, 255);
                for (const SceneGraphPortItem& port : node.getOutputPorts())
                {
                    if (port.getPort() == conn->getParentPort())
                    {
                        portCol = PortTagFactory::getInstance().getTag(port.getPortObject())->getColor();
                        break;
                    }
                }
                onRenderChildCard(conn->getChildNodeIndex(), portCol, CADacomb::GUID());
            }

            for (const SceneGraphConnectionItem* conn : linkConns)
            {
                ImU32 portCol = IM_COL32(128, 128, 128, 255);
                for (const SceneGraphPortItem& port : node.getOutputPorts())
                {
                    if (port.getPort() == conn->getParentPort())
                    {
                        portCol = PortTagFactory::getInstance().getTag(port.getPortObject())->getColor();
                        break;
                    }
                }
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

bool AssetCard::canHide() const
{
    return true;
}

void AssetCard::renderCustomBody(GatedDatabase&, const SceneGraphNodeItem&) const {}

GatedDatabase& AssetCard::getGatedDatabase() const
{
    return gatedDatabase;
}

float AssetCard::renderTitle() const
{
    std::string nodeIdStr = assetGuid.toString();

    bool visible = true;
    if (canHide())
    {
        nlohmann::json visRes = gatedDatabase
                                  .execute({
                                    {      "type", "GetAssetVisibility" },
                                    {   "version",                    1 },
                                    { "assetGuid",            nodeIdStr }
        })
                                  .toJson();
        visible               = visRes.at("visible").get<bool>();

        if (titleIconRenderer.renderVisibilityButton("##Vis_" + nodeIdStr, visible))
        {
            bool recursive = ImGui::GetIO().KeyShift;
            gatedDatabase.execute({
              {      "type", "SetAssetVisibility" },
              {   "version",                    1 },
              { "assetGuid",            nodeIdStr },
              {   "visible",             !visible },
              { "recursive",            recursive }
            });
        }
        ImGui::SameLine(0.0f, 5.0f);
    }

    bool  isDimmed  = canHide() && !visible;
    ImU32 iconColor = isDimmed ? IM_COL32(125, 130, 140, 180) : IM_COL32(235, 240, 248, 255);
    titleIconRenderer.renderIcon(getIcon(), ImGui::GetTextLineHeight(), iconColor);
    ImGui::SameLine(0.0f, 6.0f);

    float nameStartX = ImGui::GetCursorPosX();

    if (isDimmed)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    }

    ImGui::TextUnformatted(getName().c_str());

    if (isDimmed)
    {
        ImGui::PopStyleColor();
    }

    return nameStartX;
}

size_t AssetCard::countPortConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port, bool isOutput) const
{
    size_t count = 0;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (isOutput)
        {
            if (conn.getParent() == node.getNode() && conn.getParentPort() == port.getPort())
            {
                count++;
            }
        }
        else
        {
            if (conn.getChild() == node.getNode() && conn.getChildPort() == port.getPort())
            {
                count++;
            }
        }
    }
    return count;
}

void AssetCard::renderPortList(GatedDatabase&                                                               gatedDatabase,
                               const SceneGraphViewModel&                                                   model,
                               const SceneGraphNodeItem&                                                    node,
                               const std::vector<SceneGraphPortItem>&                                       ports,
                               bool                                                                         isOutput,
                               float                                                                        startX,
                               float                                                                        maxWidth,
                               float&                                                                       currentX,
                               bool&                                                                        hasAnyPill,
                               const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClick) const
{
    float            lineHeight = ImGui::GetTextLineHeight();
    float            spacingX   = lineHeight * 0.25f;
    PortPillRenderer pillMetrics(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());

    for (const SceneGraphPortItem& port : ports)
    {
        std::unique_ptr<PortTag> tag   = PortTagFactory::getInstance().getTag(port.getPortObject());
        size_t                   count = countPortConnections(model, node, port, isOutput);
        size_t                   limit = tag->getConnectionLimit();
        if ((!isOutput && tag->isAttachPort()) || (limit != std::numeric_limits<size_t>::max() && count >= limit))
        {
            continue;
        }

        float pillWidth = pillMetrics.computePillWidth(port.getGender());
        if (!hasAnyPill)
        {
            ImGui::SetCursorPosX(startX);
        }
        else if (currentX + spacingX + pillWidth <= maxWidth)
        {
            ImGui::SameLine(0.0f, spacingX);
            currentX += spacingX;
        }
        else
        {
            ImGui::SetCursorPosX(startX);
            currentX = 0.0f;
        }

        tag->render();
        if ((ImGui::IsItemClicked(ImGuiMouseButton_Left) || ImGui::IsItemClicked(ImGuiMouseButton_Right)) && onClick)
        {
            onClick(node.getNode(), port);
        }
        tag->handleDragDrop(gatedDatabase);

        currentX += pillWidth;
        hasAnyPill = true;
    }
}
