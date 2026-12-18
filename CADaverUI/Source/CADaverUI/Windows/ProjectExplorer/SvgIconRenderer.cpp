#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include "CADacomb/Geometry/VectorGraphics/Data/Path/VectorPath.h"
#include "CADacomb/Geometry/VectorGraphics/Data/VectorGroup.h"
#include "CADacomb/Geometry/VectorGraphics/Svg/SvgReader.h"

#include <algorithm>
#include <filesystem>
#include <vector>

SvgIconRenderer::SvgIconRenderer() {}

SvgIconRenderer::~SvgIconRenderer() {}

SvgIconRenderer& SvgIconRenderer::getInstance()
{
    static SvgIconRenderer instance;
    return instance;
}

void SvgIconRenderer::renderIcon(const std::string& iconName, float size, ImU32 color)
{
    ImVec2 pos = ImGui::GetCursorScreenPos();
    drawIconAt(iconName, pos, size, color);
    ImGui::Dummy(ImVec2(size, size));
}

void SvgIconRenderer::drawIconAt(const std::string& iconName, ImVec2 minPos, float size, ImU32 color)
{
    ImDrawList*                                     draw = ImGui::GetWindowDrawList();
    const CADacomb::VectorGraphics::VectorGraphics& doc  = getOrLoadIcon(iconName);
    drawDocument(draw, doc, minPos, size, color);
}

bool SvgIconRenderer::renderVisibilityButton(const std::string& buttonId, bool visible)
{
    float  size    = ImGui::GetTextLineHeight();
    ImVec2 pos     = ImGui::GetCursorScreenPos();
    bool   clicked = ImGui::InvisibleButton(buttonId.c_str(), ImVec2(size, size));
    bool   hovered = ImGui::IsItemHovered();

    ImU32 color = visible ? (hovered ? IM_COL32(255, 255, 255, 255) : IM_COL32(210, 220, 235, 230)) : (hovered ? IM_COL32(170, 175, 185, 220) : IM_COL32(115, 120, 130, 150));

    const CADacomb::VectorGraphics::VectorGraphics& doc = getOrLoadIcon(visible ? "EyeOpen" : "EyeClosed");
    drawDocument(ImGui::GetWindowDrawList(), doc, pos, size, color);
    return clicked;
}

bool SvgIconRenderer::renderUnlinkButton(const std::string& buttonId)
{
    float  size    = ImGui::GetTextLineHeight();
    ImVec2 pos     = ImGui::GetCursorScreenPos();
    bool   clicked = ImGui::InvisibleButton(buttonId.c_str(), ImVec2(size, size));
    bool   hovered = ImGui::IsItemHovered();

    ImDrawList* draw   = ImGui::GetWindowDrawList();
    ImVec2      center = ImVec2(pos.x + size * 0.5f, pos.y + size * 0.5f);
    float       radius = size * 0.5f;

    if (hovered)
    {
        draw->AddCircleFilled(center, radius, IM_COL32(200, 70, 70, 210), 16);
        ImGui::SetTooltip("Unlink");
    }
    else
    {
        draw->AddCircleFilled(center, radius, IM_COL32(65, 70, 82, 130), 16);
    }

    float  iconSize = size * 0.72f;
    ImVec2 iconMin(center.x - iconSize * 0.5f, center.y - iconSize * 0.5f);
    ImU32  iconColor = hovered ? IM_COL32(255, 255, 255, 255) : IM_COL32(205, 212, 225, 210);
    drawDocument(draw, getOrLoadIcon("Unlink"), iconMin, iconSize, iconColor);

    return clicked;
}

bool SvgIconRenderer::renderCollapseButton(const std::string& buttonId, bool expanded, bool hasContent) const
{
    float  size    = ImGui::GetTextLineHeight();
    ImVec2 pos     = ImGui::GetCursorScreenPos();
    bool   clicked = ImGui::InvisibleButton(buttonId.c_str(), ImVec2(size, size));
    bool   hovered = ImGui::IsItemHovered();

    if (hasContent)
    {
        ImDrawList* draw   = ImGui::GetWindowDrawList();
        ImVec2      center = ImVec2(pos.x + size * 0.5f, pos.y + size * 0.5f);
        float       r      = size * 0.28f;
        ImU32       col    = hovered ? IM_COL32(255, 255, 255, 255) : IM_COL32(205, 212, 225, 230);

        if (expanded)
        {
            draw->AddTriangleFilled(ImVec2(center.x - r, center.y - r * 0.5f), ImVec2(center.x + r, center.y - r * 0.5f), ImVec2(center.x, center.y + r * 0.75f), col);
        }
        else
        {
            draw->AddTriangleFilled(ImVec2(center.x - r * 0.5f, center.y - r), ImVec2(center.x + r * 0.75f, center.y), ImVec2(center.x - r * 0.5f, center.y + r), col);
        }
    }

    return hasContent && clicked;
}

const CADacomb::VectorGraphics::VectorGraphics& SvgIconRenderer::getOrLoadIcon(const std::string& iconName)
{
    std::unordered_map<std::string, CADacomb::VectorGraphics::VectorGraphics>::const_iterator it = iconCache.find(iconName);
    if (it != iconCache.end())
    {
        return it->second;
    }

    std::string path = resolveIconPath(iconName);
    if (path.empty() && iconName != "Default")
    {
        path = resolveIconPath("Default");
    }

    CADacomb::VectorGraphics::VectorGraphics doc;
    if (!path.empty())
    {
        doc = CADacomb::VectorGraphics::SvgReader::loadFromFile(path);
    }

    iconCache[iconName] = std::move(doc);
    return iconCache[iconName];
}

std::string SvgIconRenderer::resolveIconPath(const std::string& iconName) const
{
    std::string           fileName   = iconName + ".svg";
    std::filesystem::path directPath = std::filesystem::path("Icons") / fileName;
    if (std::filesystem::exists(directPath))
    {
        return directPath.string();
    }

    std::filesystem::path sourcePath = std::filesystem::path("CADaver") / "CADaverUI" / "Icons" / fileName;
    if (std::filesystem::exists(sourcePath))
    {
        return sourcePath.string();
    }

    return "";
}

void SvgIconRenderer::drawDocument(ImDrawList* draw, const CADacomb::VectorGraphics::VectorGraphics& doc, ImVec2 minPos, float size, ImU32 color) const
{
    if (doc.isEmpty())
    {
        return;
    }

    glm::dvec2 viewOrigin(0.0, 0.0);
    glm::dvec2 viewSize(24.0, 24.0);
    if (doc.hasViewBox() && doc.getViewBoxSize().x > 0.0 && doc.getViewBoxSize().y > 0.0)
    {
        viewOrigin = doc.getViewBoxOrigin();
        viewSize   = doc.getViewBoxSize();
    }

    for (const std::shared_ptr<CADacomb::VectorGraphics::VectorElement>& element : doc.getElements())
    {
        if (element)
        {
            drawElement(draw, *element, viewOrigin, viewSize, minPos, size, color);
        }
    }
}

void SvgIconRenderer::drawElement(ImDrawList*                                    draw,
                                  const CADacomb::VectorGraphics::VectorElement& element,
                                  const glm::dvec2&                              viewOrigin,
                                  const glm::dvec2&                              viewSize,
                                  ImVec2                                         minPos,
                                  float                                          size,
                                  ImU32                                          color) const
{
    if (element.getType() == CADacomb::VectorGraphics::VectorElementType::Group)
    {
        const auto& group = static_cast<const CADacomb::VectorGraphics::VectorGroup&>(element);
        for (const std::shared_ptr<CADacomb::VectorGraphics::VectorElement>& child : group.getChildren())
        {
            if (child)
            {
                drawElement(draw, *child, viewOrigin, viewSize, minPos, size, color);
            }
        }
        return;
    }

    if (element.getType() != CADacomb::VectorGraphics::VectorElementType::Path)
    {
        return;
    }

    const auto&                                  path  = static_cast<const CADacomb::VectorGraphics::VectorPath&>(element);
    const CADacomb::VectorGraphics::VectorStyle& style = path.getStyle();
    float                                        scale = size / static_cast<float>(std::max(viewSize.x, viewSize.y));

    for (const CADacomb::VectorGraphics::VectorSubpath& subpath : path.getSubpaths())
    {
        std::vector<glm::dvec2> flat = subpath.flatten(0.25);
        if (flat.size() < 2)
        {
            continue;
        }

        std::vector<ImVec2> points;
        points.reserve(flat.size());
        for (const glm::dvec2& pt : flat)
        {
            float sx = minPos.x + static_cast<float>((pt.x - viewOrigin.x) / viewSize.x) * size;
            float sy = minPos.y + static_cast<float>((pt.y - viewOrigin.y) / viewSize.y) * size;
            points.emplace_back(sx, sy);
        }

        if (style.hasFill() && subpath.isClosed() && points.size() >= 3)
        {
            draw->AddConcavePolyFilled(points.data(), static_cast<int>(points.size()), color);
        }

        if (style.hasStroke())
        {
            float       thickness = std::max(1.0f, static_cast<float>(style.getStrokeWidth()) * scale);
            ImDrawFlags flags     = subpath.isClosed() ? ImDrawFlags_Closed : ImDrawFlags_None;
            draw->AddPolyline(points.data(), static_cast<int>(points.size()), color, flags, thickness);
        }
    }
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SvgIconRenderer/LoadsIconFilesFromDisk")
{
    SvgIconRenderer       renderer;
    std::filesystem::path iconPath = std::filesystem::path("CADaver") / "CADaverUI" / "Icons" / "Triangulation.svg";
    if (std::filesystem::exists(iconPath))
    {
        CADacomb::VectorGraphics::VectorGraphics doc = CADacomb::VectorGraphics::SvgReader::loadFromFile(iconPath.string());
        CHECK_FALSE(doc.isEmpty());
    }
}
#endif
