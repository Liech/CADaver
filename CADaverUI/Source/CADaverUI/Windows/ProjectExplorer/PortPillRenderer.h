#pragma once

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <imgui.h>
#include <string>

// Renders port pills with background, directional gender triangles, and SVG icon while managing all layout and cursor positioning.
class PortPillRenderer
{
  public:
    PortPillRenderer(ImDrawList* draw, const ImVec2& startPos);
    virtual ~PortPillRenderer();

    bool drawPill(const std::string& id, const std::string& iconName, CADacomb::SceneGraph::PortGender gender, bool isAttach, ImU32 bgColor, ImU32 fgColor);

    void renderAttachmentBackground(ImU32 color, bool hovered) const;
    void renderLinkBackground(ImU32 color, bool hovered) const;
    void renderLeftTriangle(ImU32 color);
    void renderIcon(const std::string& iconName, ImU32 color);
    void renderRightTriangle(ImU32 color);

  private:
    ImVec2 computePillSize(bool hasLeftTriangle, bool hasRightTriangle);

    ImDrawList* draw       = nullptr;
    ImVec2      startPos   = ImVec2(0.0f, 0.0f);
    ImVec2      pillSize   = ImVec2(0.0f, 0.0f);
    float       lineHeight = 0.0f;
    float       cursorX    = 0.0f;

    const float paddingXFactor           = 0.3f;
    const float paddingYFactor           = 0.15f;
    const float iconSizeFactor           = 0.9f;
    const float triangleWidthFactor      = 0.28f;
    const float triangleHeightFactor     = 0.44f;
    const float triangleGapFactor        = 0.18f;
    const float attachmentRoundingFactor = 0.5f;
    const float linkRoundingFactor       = 0.15f;
    const float hoverBorderThickness     = 1.5f;

    static SvgIconRenderer iconRenderer;
};
