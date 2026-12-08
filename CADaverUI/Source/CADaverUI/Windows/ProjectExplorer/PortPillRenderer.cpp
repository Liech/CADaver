#include "Windows/ProjectExplorer/PortPillRenderer.h"

SvgIconRenderer PortPillRenderer::iconRenderer;

PortPillRenderer::PortPillRenderer(ImDrawList* draw, const ImVec2& startPos)
  : draw(draw)
  , startPos(startPos)
  , lineHeight(ImGui::GetTextLineHeight())
  , cursorX(startPos.x + lineHeight * paddingXFactor)
{
}

PortPillRenderer::~PortPillRenderer() {}

bool PortPillRenderer::drawPill(const std::string& id, const std::string& iconName, CADacomb::SceneGraph::PortGender gender, bool isAttach, ImU32 bgColor, ImU32 fgColor)
{
    bool   hasLeftTriangle  = (gender == CADacomb::SceneGraph::PortGender::Male || gender == CADacomb::SceneGraph::PortGender::Neutral);
    bool   hasRightTriangle = (gender == CADacomb::SceneGraph::PortGender::Female || gender == CADacomb::SceneGraph::PortGender::Neutral);
    ImVec2 size             = computePillSize(hasLeftTriangle, hasRightTriangle);

    ImGui::InvisibleButton(("##PortTag_" + id).c_str(), size);
    bool hovered = ImGui::IsItemHovered();

    if (isAttach)
    {
        renderAttachmentBackground(bgColor, hovered);
    }
    else
    {
        renderLinkBackground(bgColor, hovered);
    }

    if (hasLeftTriangle)
    {
        renderLeftTriangle(fgColor);
    }
    renderIcon(iconName, fgColor);
    if (hasRightTriangle)
    {
        renderRightTriangle(fgColor);
    }

    return hovered;
}

void PortPillRenderer::renderAttachmentBackground(ImU32 color, bool hovered) const
{
    ImVec2 maxPos(startPos.x + pillSize.x, startPos.y + pillSize.y);
    float  rounding = pillSize.y * attachmentRoundingFactor;
    draw->AddRectFilled(startPos, maxPos, color, rounding);
    if (hovered)
    {
        draw->AddRect(startPos, maxPos, IM_COL32(255, 255, 255, 210), rounding, 0, hoverBorderThickness);
    }
}

void PortPillRenderer::renderLinkBackground(ImU32 color, bool hovered) const
{
    ImVec2 maxPos(startPos.x + pillSize.x, startPos.y + pillSize.y);
    float  rounding = lineHeight * linkRoundingFactor;
    draw->AddRectFilled(startPos, maxPos, color, rounding);
    if (hovered)
    {
        draw->AddRect(startPos, maxPos, IM_COL32(255, 255, 255, 210), rounding, 0, hoverBorderThickness);
    }
}

void PortPillRenderer::renderLeftTriangle(ImU32 color)
{
    float centerY = startPos.y + pillSize.y * 0.5f;
    float triW    = lineHeight * triangleWidthFactor;
    float triH    = lineHeight * triangleHeightFactor;
    draw->AddTriangleFilled(ImVec2(cursorX, centerY), ImVec2(cursorX + triW, centerY - triH * 0.5f), ImVec2(cursorX + triW, centerY + triH * 0.5f), color);
    cursorX += triW + lineHeight * triangleGapFactor;
}

void PortPillRenderer::renderIcon(const std::string& iconName, ImU32 color)
{
    float  iconSize = lineHeight * iconSizeFactor;
    ImVec2 iconPos(cursorX, startPos.y + (pillSize.y - iconSize) * 0.5f);
    iconRenderer.drawIconAt(iconName, iconPos, iconSize, color);
    cursorX += iconSize;
}

void PortPillRenderer::renderRightTriangle(ImU32 color)
{
    cursorX += lineHeight * triangleGapFactor;
    float centerY = startPos.y + pillSize.y * 0.5f;
    float triW    = lineHeight * triangleWidthFactor;
    float triH    = lineHeight * triangleHeightFactor;
    draw->AddTriangleFilled(ImVec2(cursorX, centerY - triH * 0.5f), ImVec2(cursorX + triW, centerY), ImVec2(cursorX, centerY + triH * 0.5f), color);
    cursorX += triW;
}

ImVec2 PortPillRenderer::computePillSize(bool hasLeftTriangle, bool hasRightTriangle)
{
    float padX     = lineHeight * paddingXFactor;
    float padY     = lineHeight * paddingYFactor;
    float iconSize = lineHeight * iconSizeFactor;
    float triW     = lineHeight * triangleWidthFactor;
    float triGap   = lineHeight * triangleGapFactor;
    float width    = padX * 2.0f + iconSize + (hasLeftTriangle ? triW + triGap : 0.0f) + (hasRightTriangle ? triGap + triW : 0.0f);
    pillSize       = ImVec2(width, iconSize + padY * 2.0f);
    cursorX        = startPos.x + padX;
    return pillSize;
}
