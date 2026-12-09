#include "Windows/ProjectExplorer/PortTagRenderer.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <algorithm>
#include <limits>

PortTagRenderer::PortTagRenderer() {}

PortTagRenderer::~PortTagRenderer() {}

void PortTagRenderer::render(const SceneGraphViewModel&                                                   model,
                             const SceneGraphNodeItem&                                                    node,
                             float                                                                        startX,
                             float                                                                        maxWidth,
                             SvgIconRenderer&                                                             iconRenderer,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnOutputPort,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnInputPort,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClickOutputPort) const
{
    float lineHeight = ImGui::GetTextLineHeight();
    float spacingX   = lineHeight * 0.25f;
    float currentX   = 0.0f;
    bool  hasAnyPill = false;

    for (const SceneGraphPortItem& port : node.getOutputPorts())
    {
        std::unique_ptr<PortTag> tag   = tagFactory.getTag(port.getPortObject());
        size_t                   count = countOutputConnections(model, node, port);
        size_t                   limit = tag->getConnectionLimit();
        if (limit != std::numeric_limits<size_t>::max() && count >= limit)
        {
            continue;
        }

        float pillWidth = computePillWidth(port, count);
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

        renderPill(model, *tag, "##OutPill_" + port.getPort().toString(), count, true, iconRenderer, node, port, onDropOnOutputPort, onClickOutputPort);
        currentX += pillWidth;
        hasAnyPill = true;
    }

    for (const SceneGraphPortItem& port : node.getInputPorts())
    {
        std::unique_ptr<PortTag> tag   = tagFactory.getTag(port.getPortObject());
        size_t                   count = countInputConnections(model, node, port);
        size_t                   limit = tag->getConnectionLimit();
        if (tag->isAttachPort() || (limit != std::numeric_limits<size_t>::max() && count >= limit))
        {
            continue;
        }

        float pillWidth = computePillWidth(port, count);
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

        renderPill(model, *tag, "##InPill_" + port.getPort().toString(), count, false, iconRenderer, node, port, onDropOnInputPort, nullptr);
        currentX += pillWidth;
        hasAnyPill = true;
    }
}

const PortTagFactory& PortTagRenderer::getTagFactory() const
{
    return tagFactory;
}

PortTagFactory& PortTagRenderer::getTagFactory()
{
    return tagFactory;
}

size_t PortTagRenderer::countOutputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    size_t count = 0;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getParent() == node.getNode() && conn.getParentPort() == port.getPort())
        {
            count++;
        }
    }
    return count;
}

size_t PortTagRenderer::countInputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    size_t count = 0;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getChild() == node.getNode() && conn.getChildPort() == port.getPort())
        {
            count++;
        }
    }
    return count;
}

bool PortTagRenderer::canAcceptDrop(const SceneGraphViewModel& model,
                                    const SceneGraphNodeItem&  targetNode,
                                    const SceneGraphPortItem&  targetPort,
                                    const CADacomb::GUID&      draggedNodeId,
                                    bool                       isOutput) const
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

float PortTagRenderer::computePillWidth(const SceneGraphPortItem& port, size_t connectionCount) const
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

ImU32 PortTagRenderer::computeContrastingTextColor(ImU32 backgroundColor) const
{
    int   r   = (backgroundColor >> IM_COL32_R_SHIFT) & 0xFF;
    int   g   = (backgroundColor >> IM_COL32_G_SHIFT) & 0xFF;
    int   b   = (backgroundColor >> IM_COL32_B_SHIFT) & 0xFF;
    float lum = 0.299f * static_cast<float>(r) + 0.587f * static_cast<float>(g) + 0.114f * static_cast<float>(b);
    return (lum > 140.0f) ? IM_COL32(20, 22, 26, 255) : IM_COL32(245, 248, 252, 255);
}

void PortTagRenderer::renderPill(const SceneGraphViewModel&                                                   model,
                                 const PortTag&                                                               tag,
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
    ImVec2                           pillSize(computePillWidth(port, connectionCount), contentH + padY * 2.0f);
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
    float       rounding = tag.isAttachPort() ? (pillSize.y * 0.5f) : (lineHeight * 0.15f);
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
        renderTooltip(tag, port, connectionCount, isOutput);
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
    iconRenderer.drawIconAt(tag.getIconName(), iconPos, iconSize, fgColor);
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

void PortTagRenderer::renderTooltip(const PortTag& tag, const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    size_t      limit       = tag.getConnectionLimit();
    std::string limitStr    = (limit == std::numeric_limits<size_t>::max()) ? "Unlimited" : std::to_string(limit);
    std::string connStr     = std::to_string(connectionCount) + " / " + limitStr;
    std::string adapterStr  = CADacomb::SceneGraph::toString(port.getGender());
    std::string modeStr     = tag.getModeLabel();
    std::string description = tag.getDescription();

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
