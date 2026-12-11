#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Database/Port/CadaverPorts.h"
#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <limits>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>

SvgIconRenderer AssetCard::iconRenderer;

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
        tags.push_back(PortTagFactory::getInstance().getTag(port, gatedDatabase));
    }
    return tags;
}

void AssetCard::render(Windows&                   windows,
                       const SceneGraphViewModel& model,
                       size_t,
                       ImU32                                                            borderColor,
                       const CADacomb::GUID&                                            disconnectLinkId,
                       std::unordered_set<std::string>&                                 collapsedNodes,
                       const std::function<void(const CADacomb::GUID&)>&                onRightClick,
                       const std::function<void(size_t, ImU32, const CADacomb::GUID&)>& onRenderChildCard) const
{
    std::string nodeIdStr = assetGuid.toString();

    std::vector<const SceneGraphConnectionItem*> attachConns;
    std::vector<const SceneGraphConnectionItem*> linkConns;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getParent() == assetGuid)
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

    bool           hasSubtree = !attachConns.empty() || !linkConns.empty();
    bool           isExpanded = collapsedNodes.find(nodeIdStr) == collapsedNodes.end();
    nlohmann::json selRes     = gatedDatabase
                                  .execute({
                                    {      "type", "GetAssetSelection" },
                                    {   "version",                   1 },
                                    { "assetGuid",           nodeIdStr }
    })
                                  .toJson();
    bool           isSelected = selRes.at("type").get<std::string>() == "GetAssetSelection";

    ImU32 cardBg     = isSelected ? IM_COL32(36, 52, 74, 240) : IM_COL32(18, 20, 24, 235);
    ImU32 cardBorder = isSelected ? IM_COL32(110, 175, 255, 255) : borderColor;
    float borderSize = (borderColor != IM_COL32(60, 65, 75, 220) || isSelected) ? 1.6f : 1.0f;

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
            renderCollapseButton(isExpanded, collapsedNodes);
        }

        float nameStartX = renderTitle();
        handleTitleInteractions(windows, onRightClick);
        renderUnlinkButton(disconnectLinkId);
        renderCustomBody();

        float portIndent = nameStartX - ImGui::GetCursorPosX();
        if (portIndent > 0.0f)
        {
            ImGui::Indent(portIndent);
        }
        renderPortTags(windows);
        if (portIndent > 0.0f)
        {
            ImGui::Unindent(portIndent);
        }

        if (hasSubtree && isExpanded)
        {
            renderSubtree(attachConns, linkConns, collapsedNodes, onRenderChildCard);
        }
    }
    ImGui::EndChild();

    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

bool AssetCard::renderContextMenu(GatedDatabase&, Windows&) const
{
    return false;
}

void AssetCard::renderContextMenuItems(GatedDatabase&, Windows&, const SceneGraphViewModel&) const {}

bool AssetCard::canHide() const
{
    return true;
}

void AssetCard::renderCustomBody() const {}

GatedDatabase& AssetCard::getGatedDatabase() const
{
    return gatedDatabase;
}

void AssetCard::renderCollapseButton(bool& isExpanded, std::unordered_set<std::string>& collapsedNodes) const
{
    std::string nodeIdStr = assetGuid.toString();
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

        if (iconRenderer.renderVisibilityButton("##Vis_" + nodeIdStr, visible))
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
    iconRenderer.renderIcon(getIcon(), ImGui::GetTextLineHeight(), iconColor);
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

void AssetCard::handleTitleInteractions(Windows& windows, const std::function<void(const CADacomb::GUID&)>& onRightClick) const
{
    std::string nodeIdStr = assetGuid.toString();

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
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

    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
    {
        onDoubleClick(gatedDatabase, windows);
    }

    if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && onRightClick)
    {
        onRightClick(assetGuid);
    }

    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
    {
        ImGui::SetDragDropPayload("SCENEGRAPH_NODE", nodeIdStr.c_str(), nodeIdStr.size() + 1);
        ImGui::TextUnformatted(getName().c_str());
        ImGui::EndDragDropSource();
    }

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
        {
            CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
            if (draggedId != assetGuid)
            {
                handleDropOnNode(draggedId);
            }
        }
        ImGui::EndDragDropTarget();
    }
}

void AssetCard::handleDropOnNode(const CADacomb::GUID& draggedNodeId) const
{
    nlohmann::json targetPortsRes  = gatedDatabase
                                       .execute({
                                         {    "type",       "GetNodePorts" },
                                         { "version",                    1 },
                                         {    "node", assetGuid.toString() }
    })
                                       .toJson();
    nlohmann::json draggedPortsRes = gatedDatabase
                                       .execute({
                                         {    "type",           "GetNodePorts" },
                                         { "version",                        1 },
                                         {    "node", draggedNodeId.toString() }
    })
                                       .toJson();
    if (targetPortsRes.at("type").get<std::string>() != "GetNodePorts" || draggedPortsRes.at("type").get<std::string>() != "GetNodePorts")
    {
        return;
    }

    CADacomb::SceneGraph::PortFactory                        portFactory = CadaverPorts::createPortFactory();
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> targetPorts;
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> draggedPorts;
    for (const nlohmann::json& portJson : targetPortsRes.at("ports"))
    {
        targetPorts.push_back(portFactory.fromJson(portJson));
    }
    for (const nlohmann::json& portJson : draggedPortsRes.at("ports"))
    {
        draggedPorts.push_back(portFactory.fromJson(portJson));
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& targetPort : targetPorts)
    {
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& draggedPort : draggedPorts)
        {
            if (targetPort->isCompatibleWith(*draggedPort))
            {
                std::unique_ptr<PortTag> tag = PortTagFactory::getInstance().getTag(targetPort, gatedDatabase);
                gatedDatabase.execute({
                  {    "type",            "ConnectNodeToPort" },
                  { "version",                              1 },
                  {    "port", targetPort->getId().toString() },
                  {    "node",       draggedNodeId.toString() },
                  {    "mode",            tag->getModeLabel() }
                });
                return;
            }
        }
    }
}

void AssetCard::renderUnlinkButton(const CADacomb::GUID& disconnectLinkId) const
{
    if (disconnectLinkId.isEmpty())
    {
        return;
    }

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

void AssetCard::renderPortTags(Windows& windows) const
{
    std::string nodeIdStr = assetGuid.toString();

    nlohmann::json portsRes = gatedDatabase
                                .execute({
                                  {    "type", "GetNodePorts" },
                                  { "version",              1 },
                                  {    "node",      nodeIdStr }
    })
                                .toJson();

    CADacomb::SceneGraph::PortFactory                        portFactory = CadaverPorts::createPortFactory();
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> ports;
    for (const nlohmann::json& portJson : portsRes.at("ports"))
    {
        std::shared_ptr<CADacomb::SceneGraph::Port> port = portFactory.fromJson(portJson);
        ports.push_back(port);
    }

    float spacingX     = ImGui::GetTextLineHeight() * 0.25f;
    float windowRightX = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
    float lastEndX     = 0.0f;

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : ports)
    {
        std::unique_ptr<PortTag> tag      = PortTagFactory::getInstance().getTag(port, gatedDatabase);
        bool                     isOutput = port->getGender() != CADacomb::SceneGraph::PortGender::Male;
        size_t                   limit    = tag->getConnectionLimit();
        if ((!isOutput && tag->isAttachPort()) || (limit != std::numeric_limits<size_t>::max() && tag->getConnections() >= limit))
        {
            continue;
        }

        if (lastEndX > 0.0f && lastEndX + spacingX + PortPillRenderer::computePillWidth(port->getGender()) <= windowRightX)
        {
            ImGui::SameLine(0.0f, spacingX);
        }

        tag->render();
        lastEndX     = ImGui::GetItemRectMax().x;
        bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left) || ImGui::IsItemClicked(ImGuiMouseButton_Right);
        tag->handleDragDrop();

        if (isOutput && tag->hasContextMenu())
        {
            std::string popupId = "##PortMenu_" + port->getId().toString();
            if (clicked)
            {
                ImGui::OpenPopup(popupId.c_str());
            }
            if (ImGui::BeginPopup(popupId.c_str()))
            {
                tag->renderContextMenu(windows);
                ImGui::EndPopup();
            }
        }
    }
}

void AssetCard::renderSubtree(const std::vector<const SceneGraphConnectionItem*>&              attachConns,
                              const std::vector<const SceneGraphConnectionItem*>&              linkConns,
                              std::unordered_set<std::string>&                                 collapsedNodes,
                              const std::function<void(size_t, ImU32, const CADacomb::GUID&)>& onRenderChildCard) const
{
    nlohmann::json portsRes = gatedDatabase
                                .execute({
                                  {    "type",       "GetNodePorts" },
                                  { "version",                    1 },
                                  {    "node", assetGuid.toString() }
    })
                                .toJson();

    CADacomb::SceneGraph::PortFactory                        portFactory = CadaverPorts::createPortFactory();
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> ports;
    for (const nlohmann::json& portJson : portsRes.at("ports"))
    {
        ports.push_back(portFactory.fromJson(portJson));
    }

    ImGui::Spacing();
    ImVec2 railStart = ImGui::GetCursorScreenPos();
    ImGui::Indent(14.0f);

    for (const SceneGraphConnectionItem* conn : attachConns)
    {
        ImU32 portCol = IM_COL32(128, 128, 128, 255);
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : ports)
        {
            if (port->getId() == conn->getParentPort())
            {
                portCol = PortTagFactory::getInstance().getTag(port, gatedDatabase)->getColor();
                break;
            }
        }
        onRenderChildCard(conn->getChildNodeIndex(), portCol, CADacomb::GUID());
    }

    for (const SceneGraphConnectionItem* conn : linkConns)
    {
        ImU32 portCol = IM_COL32(128, 128, 128, 255);
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : ports)
        {
            if (port->getId() == conn->getParentPort())
            {
                portCol = PortTagFactory::getInstance().getTag(port, gatedDatabase)->getColor();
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
        std::string nodeIdStr = assetGuid.toString();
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
