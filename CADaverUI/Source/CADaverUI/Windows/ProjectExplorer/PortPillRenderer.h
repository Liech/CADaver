#pragma once

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <imgui.h>
#include <memory>
#include <string>

namespace CADacomb::SceneGraph
{
    class Port;
}

class GatedDatabase;
class Windows;

// Renders port pills and modular tooltip parts while managing all internal layout factors and cursor positioning.
class PortPillRenderer final
{
  public:
    PortPillRenderer(ImDrawList* draw, const ImVec2& startPos);
    virtual ~PortPillRenderer();

    bool         drawPill(const std::string& id, const std::string& iconName, CADacomb::SceneGraph::PortGender gender, bool isAttach, ImU32 bgColor, ImU32 fgColor, bool outlined = false);
    static float computePillWidth(CADacomb::SceneGraph::PortGender gender);
    static void  handleDragDrop(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, const std::string& modeLabel, GatedDatabase& gatedDatabase, Windows& windows);

    void renderAttachmentBackground(ImU32 color, bool hovered, bool outlined = false) const;
    void renderLinkBackground(ImU32 color, bool hovered, bool outlined = false) const;
    void renderLeftTriangle(ImU32 color);
    void renderIcon(const std::string& iconName, ImU32 color);
    void renderRightTriangle(ImU32 color);

    void beginTooltip(const std::string& title) const;
    bool beginTooltipTable() const;
    void renderTooltipRow(const std::string& label, const std::string& value) const;
    void endTooltipTable() const;
    void endTooltip(const std::string& description) const;

  private:
    ImVec2 computePillSize(bool hasLeftTriangle, bool hasRightTriangle);

    ImDrawList* draw       = nullptr;
    ImVec2      startPos   = ImVec2(0.0f, 0.0f);
    ImVec2      pillSize   = ImVec2(0.0f, 0.0f);
    float       lineHeight = 0.0f;
    float       cursorX    = 0.0f;

    static constexpr float paddingXFactor           = 0.3f;
    static constexpr float paddingYFactor           = 0.15f;
    static constexpr float iconSizeFactor           = 0.9f;
    static constexpr float triangleWidthFactor      = 0.28f;
    static constexpr float triangleHeightFactor     = 0.44f;
    static constexpr float triangleGapFactor        = 0.18f;
    static constexpr float attachmentRoundingFactor = 0.5f;
    static constexpr float linkRoundingFactor       = 0.15f;
    static constexpr float hoverBorderThickness     = 1.5f;
    static constexpr float tooltipWrapWidth         = 240.0f;
    static constexpr float tooltipMinDividerWidth   = 180.0f;
    static constexpr float tooltipDashLength        = 5.0f;
    static constexpr float tooltipDashGap           = 4.0f;
};
