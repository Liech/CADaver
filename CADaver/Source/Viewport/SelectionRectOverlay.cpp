#include "Viewport/SelectionRectOverlay.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>

SelectionRectOverlay::SelectionRectOverlay() {}

SelectionRectOverlay::~SelectionRectOverlay() {}

std::string SelectionRectOverlay::getModeLabel(RectSelectionContainment containment, RectSelectionVisibility visibility)
{
    std::string containmentLabel = (containment == RectSelectionContainment::Include) ? "Include" : "Touch";
    std::string visibilityLabel  = (visibility == RectSelectionVisibility::XRay) ? "X-Ray" : "Visible";
    return containmentLabel + " | " + visibilityLabel;
}

glm::uvec3 SelectionRectOverlay::getModeRgb(RectSelectionContainment containment, RectSelectionVisibility visibility)
{
    if (visibility == RectSelectionVisibility::XRay)
    {
        if (containment == RectSelectionContainment::Include)
        {
            return glm::uvec3(60, 150, 255);
        }
        return glm::uvec3(65, 205, 115);
    }

    if (containment == RectSelectionContainment::Include)
    {
        return glm::uvec3(255, 160, 45);
    }
    return glm::uvec3(195, 105, 255);
}

void SelectionRectOverlay::drawDashedLine(ImDrawList* drawList, const glm::vec2& a, const glm::vec2& b, uint32_t color, float thickness, float dashLength, float gapLength)
{
    glm::vec2 diff   = b - a;
    float     length = glm::length(diff);
    if (length < 1e-4f)
    {
        return;
    }

    glm::vec2 dir  = diff / length;
    float     step = dashLength + gapLength;
    for (float pos = 0.0f; pos < length; pos += step)
    {
        float     endPos = std::min(pos + dashLength, length);
        glm::vec2 p0     = a + dir * pos;
        glm::vec2 p1     = a + dir * endPos;
        drawList->AddLine(ImVec2(p0.x, p0.y), ImVec2(p1.x, p1.y), color, thickness);
    }
}

void SelectionRectOverlay::render(const glm::vec2& startPos, const glm::vec2& endPos, const glm::vec2& viewportPos, RectSelectionContainment containment, RectSelectionVisibility visibility) const
{
    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    if (!drawList)
    {
        return;
    }

    glm::vec2 minPt(std::min(startPos.x, endPos.x) + viewportPos.x, std::min(startPos.y, endPos.y) + viewportPos.y);
    glm::vec2 maxPt(std::max(startPos.x, endPos.x) + viewportPos.x, std::max(startPos.y, endPos.y) + viewportPos.y);

    glm::uvec3 rgb         = getModeRgb(containment, visibility);
    uint32_t   fillColor   = IM_COL32(rgb.r, rgb.g, rgb.b, 42);
    uint32_t   borderColor = IM_COL32(rgb.r, rgb.g, rgb.b, 235);

    drawList->AddRectFilled(ImVec2(minPt.x, minPt.y), ImVec2(maxPt.x, maxPt.y), fillColor);

    if (containment == RectSelectionContainment::Include)
    {
        drawList->AddRect(ImVec2(minPt.x, minPt.y), ImVec2(maxPt.x, maxPt.y), borderColor, 0.0f, 0, 2.0f);
    }
    else
    {
        glm::vec2 topLeft(minPt.x, minPt.y);
        glm::vec2 topRight(maxPt.x, minPt.y);
        glm::vec2 bottomRight(maxPt.x, maxPt.y);
        glm::vec2 bottomLeft(minPt.x, maxPt.y);
        drawDashedLine(drawList, topLeft, topRight, borderColor, 2.0f, 8.0f, 5.0f);
        drawDashedLine(drawList, topRight, bottomRight, borderColor, 2.0f, 8.0f, 5.0f);
        drawDashedLine(drawList, bottomRight, bottomLeft, borderColor, 2.0f, 8.0f, 5.0f);
        drawDashedLine(drawList, bottomLeft, topLeft, borderColor, 2.0f, 8.0f, 5.0f);
    }

    std::string label    = getModeLabel(containment, visibility);
    ImVec2      textSize = ImGui::CalcTextSize(label.c_str());
    float       padX     = 6.0f;
    float       padY     = 3.0f;
    float       badgeW   = textSize.x + padX * 2.0f;
    float       badgeH   = textSize.y + padY * 2.0f;

    float badgeX = minPt.x;
    float badgeY = std::max(viewportPos.y + 4.0f, minPt.y - badgeH - 4.0f);

    uint32_t badgeBg   = IM_COL32(20, 22, 28, 220);
    uint32_t textColor = IM_COL32(245, 247, 250, 255);

    drawList->AddRectFilled(ImVec2(badgeX, badgeY), ImVec2(badgeX + badgeW, badgeY + badgeH), badgeBg, 3.0f);
    drawList->AddRect(ImVec2(badgeX, badgeY), ImVec2(badgeX + badgeW, badgeY + badgeH), borderColor, 3.0f, 0, 1.5f);
    drawList->AddText(ImVec2(badgeX + padX, badgeY + padY), textColor, label.c_str());
}
