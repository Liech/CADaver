#include "Windows/ProjectExplorer/PortTagRenderer.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"

#include <limits>

PortTagRenderer::PortTagRenderer() {}

PortTagRenderer::~PortTagRenderer() {}

void PortTagRenderer::render(const SceneGraphViewModel&                                                   model,
                             const SceneGraphNodeItem&                                                    node,
                             float                                                                        startX,
                             float                                                                        maxWidth,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnOutputPort,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnInputPort,
                             const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClickOutputPort) const
{
    float spacingX   = 5.0f;
    float padX       = 8.0f;
    float currentX   = 0.0f;
    bool  hasAnyPill = false;

    for (const SceneGraphPortItem& port : node.getOutputPorts())
    {
        size_t count = countOutputConnections(model, node, port);
        if (isPortFull(port, count, true))
        {
            continue;
        }

        std::string label     = buildPortLabel(port, count);
        float       pillWidth = ImGui::CalcTextSize(label.c_str()).x + padX * 2.0f;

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

        renderPill("##OutPill_" + port.getPort().toString(), label, port.getColor(), node, port, onDropOnOutputPort, onClickOutputPort);
        currentX += pillWidth;
        hasAnyPill = true;
    }

    for (const SceneGraphPortItem& port : node.getInputPorts())
    {
        if (port.getType() == "Base")
        {
            continue;
        }

        size_t count = countInputConnections(model, node, port);
        if (isPortFull(port, count, false))
        {
            continue;
        }

        std::string label     = buildPortLabel(port, count);
        float       pillWidth = ImGui::CalcTextSize(label.c_str()).x + padX * 2.0f;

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

        renderPill("##InPill_" + port.getPort().toString(), label, port.getColor(), node, port, onDropOnInputPort, nullptr);
        currentX += pillWidth;
        hasAnyPill = true;
    }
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

bool PortTagRenderer::isPortFull(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const
{
    size_t limit = (isOutput && port.getType() == "Base") ? port.getMaxAttachments() : port.getMaxLinks();
    if (limit == std::numeric_limits<size_t>::max())
    {
        return false;
    }
    return connectionCount >= limit;
}

std::string PortTagRenderer::buildPortLabel(const SceneGraphPortItem& port, size_t connectionCount) const
{
    if (port.getType() == "Base")
    {
        return std::to_string(connectionCount) + (connectionCount == 1 ? " Child" : " Childs");
    }

    if (port.getMaxLinks() == 1 && connectionCount == 0)
    {
        return "No " + port.getName();
    }

    return std::to_string(connectionCount) + " " + port.getName() + (connectionCount == 1 ? "" : "s");
}

ImU32 PortTagRenderer::computeContrastingTextColor(ImU32 backgroundColor) const
{
    int   r   = (backgroundColor >> IM_COL32_R_SHIFT) & 0xFF;
    int   g   = (backgroundColor >> IM_COL32_G_SHIFT) & 0xFF;
    int   b   = (backgroundColor >> IM_COL32_B_SHIFT) & 0xFF;
    float lum = 0.299f * static_cast<float>(r) + 0.587f * static_cast<float>(g) + 0.114f * static_cast<float>(b);
    return (lum > 140.0f) ? IM_COL32(20, 22, 26, 255) : IM_COL32(245, 248, 252, 255);
}

void PortTagRenderer::renderPill(const std::string&                                                           pillId,
                                 const std::string&                                                           label,
                                 ImU32                                                                        color,
                                 const SceneGraphNodeItem&                                                    node,
                                 const SceneGraphPortItem&                                                    port,
                                 const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDrop,
                                 const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClick) const
{
    float  padX     = 8.0f;
    float  padY     = 2.0f;
    ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
    ImVec2 pillSize(textSize.x + padX * 2.0f, textSize.y + padY * 2.0f);
    ImVec2 pos = ImGui::GetCursorScreenPos();

    bool clicked = ImGui::InvisibleButton(pillId.c_str(), pillSize);
    bool hovered = ImGui::IsItemHovered();
    if ((clicked || ImGui::IsItemClicked(ImGuiMouseButton_Right)) && onClick)
    {
        onClick(node.getNode(), port);
    }

    ImDrawList* draw     = ImGui::GetWindowDrawList();
    float       rounding = pillSize.y * 0.5f;
    ImVec2      maxPos(pos.x + pillSize.x, pos.y + pillSize.y);

    draw->AddRectFilled(pos, maxPos, color, rounding);
    if (hovered)
    {
        draw->AddRect(pos, maxPos, IM_COL32(255, 255, 255, 210), rounding, 0, 1.5f);
    }

    ImU32 textColor = computeContrastingTextColor(color);
    draw->AddText(ImVec2(pos.x + padX, pos.y + padY), textColor, label.c_str());

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
        {
            CADacomb::GUID draggedId(std::string(static_cast<const char*>(payload->Data)));
            if (draggedId != node.getNode() && onDrop)
            {
                onDrop(draggedId, port);
            }
        }
        ImGui::EndDragDropTarget();
    }
}
