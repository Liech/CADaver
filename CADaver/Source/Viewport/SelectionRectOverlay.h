#pragma once

#include "Workspace/Selection/Picking/RectSelectionContainment.h"
#include "Workspace/Selection/Picking/RectSelectionVisibility.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <string>

struct ImDrawList;

// Renders the 2D marquee selection rectangle with mode-specific color, border style, and header label.
class SelectionRectOverlay final
{
  public:
    SelectionRectOverlay();
    virtual ~SelectionRectOverlay();

    void render(const glm::vec2& startPos, const glm::vec2& endPos, const glm::vec2& viewportPos, RectSelectionContainment containment, RectSelectionVisibility visibility) const;

  private:
    static std::string getModeLabel(RectSelectionContainment containment, RectSelectionVisibility visibility);
    static glm::uvec3  getModeRgb(RectSelectionContainment containment, RectSelectionVisibility visibility);
    static void        drawDashedLine(ImDrawList* drawList, const glm::vec2& a, const glm::vec2& b, uint32_t color, float thickness, float dashLength, float gapLength);
};
