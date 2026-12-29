#pragma once

#include "CADacomb/Geometry/VectorGraphics/Data/VectorGraphics.h"

#include <imgui.h>
#include <string>
#include <unordered_map>

// Loads regular SVG icon files via CADacomb::VectorGraphics::SvgReader and draws them onto ImDrawList.
class SvgIconRenderer final
{
  public:
    SvgIconRenderer();
    virtual ~SvgIconRenderer();

    static SvgIconRenderer& getInstance();

    void renderIcon(const std::string& iconName, float size, ImU32 color);
    void drawIconAt(const std::string& iconName, ImVec2 minPos, float size, ImU32 color);
    bool renderVisibilityButton(const std::string& buttonId, bool visible);
    bool renderUnlinkButton(const std::string& buttonId);
    bool renderCollapseButton(const std::string& buttonId, bool expanded, bool hasContent) const;

  private:
    const CADacomb::VectorGraphics::VectorGraphics& getOrLoadIcon(const std::string& iconName);
    std::string                                     resolveIconPath(const std::string& iconName) const;
    void                                            drawDocument(ImDrawList* draw, const CADacomb::VectorGraphics::VectorGraphics& doc, ImVec2 minPos, float size, ImU32 color) const;
    void drawElement(ImDrawList* draw, const CADacomb::VectorGraphics::VectorElement& element, const glm::dvec2& viewOrigin, const glm::dvec2& viewSize, ImVec2 minPos, float size, ImU32 color) const;

    std::unordered_map<std::string, CADacomb::VectorGraphics::VectorGraphics> iconCache;
};
