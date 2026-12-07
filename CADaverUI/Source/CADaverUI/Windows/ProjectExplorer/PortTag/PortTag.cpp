#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <algorithm>
#include <cstring>
#include <limits>

PortTag::PortTag() {}

PortTag::~PortTag() {}

bool PortTag::isFull(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    size_t limit = getConnectionLimit(port, isOutput);
    if (limit == std::numeric_limits<size_t>::max())
    {
        return false;
    }
    return connectionCount >= limit;
}

bool PortTag::shouldDisplay(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    return !isFull(port, connectionCount, isOutput);
}

bool PortTag::canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const SceneGraphPortItem& targetPort, const CADacomb::GUID& draggedNodeId, bool isOutput) const
{
    if (draggedNodeId == targetNode.getNode() || !model.hasNode(draggedNodeId))
    {
        return false;
    }

    const SceneGraphNodeItem&              draggedNode    = model.getNodes()[model.getNodeIndex(draggedNodeId)];
    const std::vector<SceneGraphPortItem>& candidatePorts = isOutput ? draggedNode.getInputPorts() : draggedNode.getOutputPorts();
    for (const SceneGraphPortItem& candidate : candidatePorts)
    {
        if (candidate.getType() == targetPort.getType())
        {
            return true;
        }
    }
    return false;
}

float PortTag::computeWidth(const SceneGraphPortItem& port, size_t connectionCount) const
{
    float                            lineHeight  = ImGui::GetTextLineHeight();
    float                            padX        = lineHeight * 0.3f;
    float                            iconSize    = lineHeight * 0.9f;
    float                            countGap    = lineHeight * 0.2f;
    float                            triW        = lineHeight * 0.28f;
    float                            triGap      = lineHeight * 0.18f;
    CADacomb::SceneGraph::PortGender gender      = port.getGender();
    bool                             hasLeftTri  = (gender == CADacomb::SceneGraph::PortGender::Male || gender == CADacomb::SceneGraph::PortGender::Neutral);
    bool                             hasRightTri = (gender == CADacomb::SceneGraph::PortGender::Female || gender == CADacomb::SceneGraph::PortGender::Neutral);

    float width = padX * 2.0f + iconSize;
    if (hasLeftTri)
    {
        width += triW + triGap;
    }
    if (connectionCount > 0)
    {
        width += countGap + ImGui::CalcTextSize(std::to_string(connectionCount).c_str()).x;
    }
    if (hasRightTri)
    {
        width += triGap + triW;
    }
    return width;
}

void PortTag::render(const SceneGraphViewModel&                                                   model,
                     const std::string&                                                           pillId,
                     size_t                                                                       connectionCount,
                     bool                                                                         isOutput,
                     SvgIconRenderer&                                                             iconRenderer,
                     const SceneGraphNodeItem&                                                    node,
                     const SceneGraphPortItem&                                                    port,
                     const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDrop,
                     const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClick) const
{
    float                            lineHeight  = ImGui::GetTextLineHeight();
    float                            padX        = lineHeight * 0.3f;
    float                            padY        = lineHeight * 0.15f;
    float                            iconSize    = lineHeight * 0.9f;
    float                            countGap    = lineHeight * 0.2f;
    float                            triW        = lineHeight * 0.28f;
    float                            triH        = lineHeight * 0.44f;
    float                            triGap      = lineHeight * 0.18f;
    CADacomb::SceneGraph::PortGender gender      = port.getGender();
    bool                             hasLeftTri  = (gender == CADacomb::SceneGraph::PortGender::Male || gender == CADacomb::SceneGraph::PortGender::Neutral);
    bool                             hasRightTri = (gender == CADacomb::SceneGraph::PortGender::Female || gender == CADacomb::SceneGraph::PortGender::Neutral);
    std::string                      countStr    = connectionCount > 0 ? std::to_string(connectionCount) : "";
    ImVec2                           textSize    = countStr.empty() ? ImVec2(0.0f, 0.0f) : ImGui::CalcTextSize(countStr.c_str());
    float                            contentH    = iconSize > textSize.y ? iconSize : textSize.y;
    ImVec2                           pillSize(computeWidth(port, connectionCount), contentH + padY * 2.0f);
    ImVec2                           pos = ImGui::GetCursorScreenPos();

    bool clicked = ImGui::InvisibleButton(pillId.c_str(), pillSize);
    bool hovered = ImGui::IsItemHovered();
    if ((clicked || ImGui::IsItemClicked(ImGuiMouseButton_Right)) && onClick)
    {
        onClick(node.getNode(), port);
    }

    bool                isDropCompatible = false;
    const ImGuiPayload* activePayload    = ImGui::GetDragDropPayload();
    if (activePayload && activePayload->IsDataType("SCENEGRAPH_NODE") && activePayload->Data != nullptr)
    {
        CADacomb::GUID draggedId(std::string(static_cast<const char*>(activePayload->Data)));
        isDropCompatible = canAcceptDrop(model, node, port, draggedId, isOutput);
    }

    ImDrawList* draw     = ImGui::GetWindowDrawList();
    ImU32       color    = port.getColor();
    float       rounding = isAttachPort() ? (pillSize.y * 0.5f) : (lineHeight * 0.15f);
    ImVec2      maxPos(pos.x + pillSize.x, pos.y + pillSize.y);

    draw->AddRectFilled(pos, maxPos, color, rounding);
    if (isDropCompatible)
    {
        ImU32 borderCol = hovered ? IM_COL32(255, 235, 110, 255) : IM_COL32(130, 235, 170, 220);
        draw->AddRect(pos, maxPos, borderCol, rounding, 0, hovered ? 2.2f : 1.5f);
    }
    else if (hovered)
    {
        draw->AddRect(pos, maxPos, IM_COL32(255, 255, 255, 210), rounding, 0, 1.5f);
    }

    if (hovered)
    {
        renderTooltip(port, connectionCount, isOutput);
    }

    ImU32 fgColor = computeContrastingTextColor(color);
    float centerY = pos.y + pillSize.y * 0.5f;
    float cursorX = pos.x + padX;

    if (hasLeftTri)
    {
        ImVec2 tip(cursorX, centerY);
        ImVec2 top(cursorX + triW, centerY - triH * 0.5f);
        ImVec2 bot(cursorX + triW, centerY + triH * 0.5f);
        draw->AddTriangleFilled(tip, top, bot, fgColor);
        cursorX += triW + triGap;
    }

    ImVec2 iconPos(cursorX, pos.y + (pillSize.y - iconSize) * 0.5f);
    iconRenderer.drawIconAt(getIconName(), iconPos, iconSize, fgColor);
    cursorX += iconSize;

    if (!countStr.empty())
    {
        cursorX += countGap;
        ImVec2 textPos(cursorX, pos.y + (pillSize.y - textSize.y) * 0.5f);
        draw->AddText(textPos, fgColor, countStr.c_str());
        cursorX += textSize.x;
    }

    if (hasRightTri)
    {
        cursorX += triGap;
        ImVec2 top(cursorX, centerY - triH * 0.5f);
        ImVec2 bot(cursorX, centerY + triH * 0.5f);
        ImVec2 tip(cursorX + triW, centerY);
        draw->AddTriangleFilled(top, tip, bot, fgColor);
    }

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
        {
            CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
            if (canAcceptDrop(model, node, port, draggedId, isOutput) && onDrop)
            {
                onDrop(draggedId, port);
            }
        }
        ImGui::EndDragDropTarget();
    }
}

bool PortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode PortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string PortTag::getModeLabel() const
{
    return "Link";
}

size_t PortTag::getConnectionLimit(const SceneGraphPortItem& port, bool isOutput) const
{
    (void)isOutput;
    return port.getMaxLinks();
}

std::string PortTag::getIconName() const
{
    return "Default";
}

std::string PortTag::getDescription(const SceneGraphPortItem& port) const
{
    return "Connects compatible " + port.getType() + " ports.";
}

bool PortTag::hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)node;
    (void)port;
    return false;
}

void PortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)gatedDatabase;
    (void)windows;
    (void)node;
    (void)port;
}

void PortTag::computeAttachBinding(GatedDatabase&            gatedDatabase,
                                   const CADacomb::GUID&     parentNodeId,
                                   const CADacomb::GUID&     childNodeId,
                                   const SceneGraphPortItem& parentPort,
                                   std::vector<double>&      outParentParameters,
                                   glm::dmat4&               outLocalOffset) const
{
    (void)gatedDatabase;
    (void)parentNodeId;
    (void)childNodeId;
    outParentParameters = parentPort.getDefaultParameters();
    outLocalOffset      = glm::dmat4(1.0);
}

void PortTag::renderTooltip(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    size_t      limit       = getConnectionLimit(port, isOutput);
    std::string limitStr    = (limit == std::numeric_limits<size_t>::max()) ? "Unlimited" : std::to_string(limit);
    std::string connStr     = std::to_string(connectionCount) + " / " + limitStr;
    std::string adapterStr  = CADacomb::SceneGraph::toString(port.getGender());
    std::string modeStr     = getModeLabel();
    std::string description = getDescription(port);

    ImGui::BeginTooltip();
    ImGui::TextUnformatted(port.getName().c_str());
    ImGui::Spacing();

    if (ImGui::BeginTable("##PortTooltipTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit))
    {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Connections");
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(connStr.c_str());

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Adapter");
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(adapterStr.c_str());

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Type");
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(port.getType().c_str());

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Mode");
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(modeStr.c_str());

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Port");
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(port.getClassName().c_str());

        renderTooltipDetails(port, connectionCount, isOutput);
        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImVec2      lineStart = ImGui::GetCursorScreenPos();
    float       lineWidth = std::max(ImGui::GetContentRegionAvail().x, 180.0f);
    ImDrawList* drawList  = ImGui::GetWindowDrawList();
    ImU32       dashColor = IM_COL32(150, 158, 170, 160);
    float       dashLen   = 5.0f;
    float       gapLen    = 4.0f;
    for (float x = 0.0f; x < lineWidth; x += dashLen + gapLen)
    {
        float xEnd = std::min(x + dashLen, lineWidth);
        drawList->AddLine(ImVec2(lineStart.x + x, lineStart.y), ImVec2(lineStart.x + xEnd, lineStart.y), dashColor, 1.0f);
    }
    ImGui::Dummy(ImVec2(lineWidth, 4.0f));

    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 240.0f);
    ImGui::TextDisabled("%s", description.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void PortTag::renderTooltipDetails(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    (void)port;
    (void)connectionCount;
    (void)isOutput;
}

ImU32 PortTag::computeContrastingTextColor(ImU32 backgroundColor) const
{
    int   r   = (backgroundColor >> IM_COL32_R_SHIFT) & 0xFF;
    int   g   = (backgroundColor >> IM_COL32_G_SHIFT) & 0xFF;
    int   b   = (backgroundColor >> IM_COL32_B_SHIFT) & 0xFF;
    float lum = 0.299f * static_cast<float>(r) + 0.587f * static_cast<float>(g) + 0.114f * static_cast<float>(b);
    return (lum > 140.0f) ? IM_COL32(20, 22, 26, 255) : IM_COL32(245, 248, 252, 255);
}
