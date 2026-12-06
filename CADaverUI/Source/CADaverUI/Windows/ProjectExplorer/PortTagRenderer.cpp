#include "Windows/ProjectExplorer/PortTagRenderer.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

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
        size_t count = countOutputConnections(model, node, port);
        if (isPortFull(port, count, true))
        {
            continue;
        }

        std::string tooltip   = buildPortTooltip(port, count);
        std::string iconName  = resolvePortIconName(port);
        float       pillWidth = computePillWidth(port, count);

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

        renderPill("##OutPill_" + port.getPort().toString(), iconName, tooltip, count, port.getColor(), iconRenderer, node, port, onDropOnOutputPort, onClickOutputPort);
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

        std::string tooltip   = buildPortTooltip(port, count);
        std::string iconName  = resolvePortIconName(port);
        float       pillWidth = computePillWidth(port, count);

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

        renderPill("##InPill_" + port.getPort().toString(), iconName, tooltip, count, port.getColor(), iconRenderer, node, port, onDropOnInputPort, nullptr);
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

std::string PortTagRenderer::buildPortTooltip(const SceneGraphPortItem& port, size_t connectionCount) const
{
    std::string modeLabel   = (port.getType() == "Base") ? "Attach" : "Link";
    std::string genderLabel = CADacomb::SceneGraph::toString(port.getGender());
    std::string suffix      = " (" + modeLabel + ", " + genderLabel + ")";

    if (port.getType() == "Base")
    {
        return std::to_string(connectionCount) + (connectionCount == 1 ? " Child" : " Childs") + suffix;
    }

    if (port.getMaxLinks() == 1 && connectionCount == 0)
    {
        return "No " + port.getName() + suffix;
    }

    return std::to_string(connectionCount) + " " + port.getName() + (connectionCount == 1 ? "" : "s") + suffix;
}

std::string PortTagRenderer::resolvePortIconName(const SceneGraphPortItem& port) const
{
    const std::string& type = port.getType();
    if (type == "Base")
    {
        return "Children";
    }
    if (type == "Texture")
    {
        return "TextureResource";
    }
    if (type == "UV")
    {
        return "UVResource";
    }
    if (type == "FaceValues")
    {
        return "FaceValuesResource";
    }
    if (type == "Skinning")
    {
        return "TriangulationSkinningResource";
    }
    if (type == "Skeleton")
    {
        return "Skeleton";
    }
    if (type == "Animation")
    {
        return "AnimationResource";
    }
    if (type == "Physics")
    {
        return "RigidBodyResource";
    }
    if (type == "Text")
    {
        return "TextNote";
    }
    if (type == "JointLimit")
    {
        return "JointLimit";
    }
    if (type == "JointMotor")
    {
        return "JointMotor";
    }
    if (type == "JointBreak")
    {
        return "JointBreak";
    }
    return "Default";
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

void PortTagRenderer::renderPill(const std::string&                                                           pillId,
                                 const std::string&                                                           iconName,
                                 const std::string&                                                           tooltip,
                                 size_t                                                                       connectionCount,
                                 ImU32                                                                        color,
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

    ImDrawList* draw     = ImGui::GetWindowDrawList();
    bool        isAttach = (port.getType() == "Base");
    float       rounding = isAttach ? (pillSize.y * 0.5f) : (lineHeight * 0.15f);
    ImVec2      maxPos(pos.x + pillSize.x, pos.y + pillSize.y);

    draw->AddRectFilled(pos, maxPos, color, rounding);
    if (hovered)
    {
        draw->AddRect(pos, maxPos, IM_COL32(255, 255, 255, 210), rounding, 0, 1.5f);
        ImGui::SetTooltip("%s", tooltip.c_str());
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
    iconRenderer.drawIconAt(iconName, iconPos, iconSize, fgColor);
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
            if (draggedId != node.getNode() && onDrop)
            {
                onDrop(draggedId, port);
            }
        }
        ImGui::EndDragDropTarget();
    }
}
