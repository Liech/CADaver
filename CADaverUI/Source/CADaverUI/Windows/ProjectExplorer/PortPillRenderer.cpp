#include "Windows/ProjectExplorer/PortPillRenderer.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Core/Utility/MatrixJson.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <glm/glm.hpp>
#include <memory>
#include <nlohmann/json.hpp>

PortPillRenderer::PortPillRenderer(ImDrawList* draw, const ImVec2& startPos)
  : draw(draw)
  , startPos(startPos)
  , lineHeight(ImGui::GetTextLineHeight())
  , cursorX(startPos.x + lineHeight * paddingXFactor)
{
}

PortPillRenderer::~PortPillRenderer() {}

bool PortPillRenderer::drawPill(const std::string& id, const std::string& iconName, CADacomb::SceneGraph::PortGender gender, bool isAttach, ImU32 bgColor, ImU32 fgColor, bool outlined)
{
    bool   hasLeftTriangle  = (gender == CADacomb::SceneGraph::PortGender::Male || gender == CADacomb::SceneGraph::PortGender::Neutral);
    bool   hasRightTriangle = (gender == CADacomb::SceneGraph::PortGender::Female || gender == CADacomb::SceneGraph::PortGender::Neutral);
    ImVec2 size             = computePillSize(hasLeftTriangle, hasRightTriangle);

    ImGui::InvisibleButton(("##PortTag_" + id).c_str(), size);
    bool hovered = ImGui::IsItemHovered();

    if (isAttach)
    {
        renderAttachmentBackground(bgColor, hovered, outlined);
    }
    else
    {
        renderLinkBackground(bgColor, hovered, outlined);
    }

    ImU32 symbolColor = outlined ? bgColor : fgColor;
    if (hasLeftTriangle)
    {
        renderLeftTriangle(symbolColor);
    }
    renderIcon(iconName, symbolColor);
    if (hasRightTriangle)
    {
        renderRightTriangle(symbolColor);
    }

    return hovered;
}

void PortPillRenderer::handleDragDrop(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, const std::string& modeLabel, GatedDatabase& gatedDatabase, Windows& windows)
{
    if (!ImGui::BeginDragDropTarget())
    {
        return;
    }

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
    {
        std::string draggedNodeId(static_cast<const char*>(payload->Data));
        windows.enqueue({
          {    "type",      "ConnectNodeToPort" },
          { "version",                        1 },
          {    "port", port->getId().toString() },
          {    "node",            draggedNodeId },
          {    "mode",                modeLabel }
        });
    }

    if (port->getGender() != CADacomb::SceneGraph::PortGender::Male)
    {
        if (const ImGuiPayload* portPayload = ImGui::AcceptDragDropPayload("SCENEGRAPH_PORT"))
        {
            std::string raw(static_cast<const char*>(portPayload->Data));
            size_t      sep = raw.find('|');
            if (sep != std::string::npos)
            {
                std::string    draggedNodeId = raw.substr(0, sep);
                std::string    draggedPortId = raw.substr(sep + 1);
                CADacomb::GUID parentOwner;
                {
                    const ProjectReadView*           view = windows.getReadView();
                    std::unique_ptr<ProjectReadView> owned;
                    if (!view)
                    {
                        owned = gatedDatabase.getReadView();
                        view  = owned.get();
                    }
                    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = view ? view->getProject().getSceneGraph().lock() : nullptr;
                    if (graph)
                    {
                        parentOwner = graph->getPortOwner(port->getId());
                    }
                }
                if (!parentOwner.isEmpty())
                {
                    std::string parentNodeId = parentOwner.toString();
                    if (parentNodeId != draggedNodeId)
                    {
                        windows.enqueue({
                          {                   "type",                      "ConnectPorts" },
                          {                "version",                                   1 },
                          {                   "mode",                           modeLabel },
                          {                 "parent",                        parentNodeId },
                          {             "parentPort",            port->getId().toString() },
                          {       "parentParameters",             nlohmann::json::array() },
                          {                  "child",                       draggedNodeId },
                          {              "childPort",                       draggedPortId },
                          {        "childParameters",             nlohmann::json::array() },
                          {            "localOffset", MatrixJson::toJson(glm::dmat4(1.0)) },
                          { "preserveWorldTransform",                                true }
                        });
                    }
                }
            }
        }
    }

    ImGui::EndDragDropTarget();
}

float PortPillRenderer::computePillWidth(CADacomb::SceneGraph::PortGender gender)
{
    float textLineHeight   = ImGui::GetTextLineHeight();
    bool  hasLeftTriangle  = (gender == CADacomb::SceneGraph::PortGender::Male || gender == CADacomb::SceneGraph::PortGender::Neutral);
    bool  hasRightTriangle = (gender == CADacomb::SceneGraph::PortGender::Female || gender == CADacomb::SceneGraph::PortGender::Neutral);
    float padX             = textLineHeight * paddingXFactor;
    float iconSize         = textLineHeight * iconSizeFactor;
    float triW             = textLineHeight * triangleWidthFactor;
    float triGap           = textLineHeight * triangleGapFactor;
    return padX * 2.0f + iconSize + (hasLeftTriangle ? triW + triGap : 0.0f) + (hasRightTriangle ? triGap + triW : 0.0f);
}

void PortPillRenderer::renderAttachmentBackground(ImU32 color, bool hovered, bool outlined) const
{
    ImVec2 maxPos(startPos.x + pillSize.x, startPos.y + pillSize.y);
    float  rounding = pillSize.y * attachmentRoundingFactor;
    if (outlined)
    {
        ImU32 fillColor   = hovered ? IM_COL32(38, 42, 52, 230) : IM_COL32(24, 27, 34, 200);
        ImU32 borderColor = hovered ? IM_COL32(255, 255, 255, 210) : color;
        draw->AddRectFilled(startPos, maxPos, fillColor, rounding);
        draw->AddRect(startPos, maxPos, borderColor, rounding, 0, hoverBorderThickness);
    }
    else
    {
        draw->AddRectFilled(startPos, maxPos, color, rounding);
        if (hovered)
        {
            draw->AddRect(startPos, maxPos, IM_COL32(255, 255, 255, 210), rounding, 0, hoverBorderThickness);
        }
    }
}

void PortPillRenderer::renderLinkBackground(ImU32 color, bool hovered, bool outlined) const
{
    ImVec2 maxPos(startPos.x + pillSize.x, startPos.y + pillSize.y);
    float  rounding = lineHeight * linkRoundingFactor;
    if (outlined)
    {
        ImU32 fillColor   = hovered ? IM_COL32(38, 42, 52, 230) : IM_COL32(24, 27, 34, 200);
        ImU32 borderColor = hovered ? IM_COL32(255, 255, 255, 210) : color;
        draw->AddRectFilled(startPos, maxPos, fillColor, rounding);
        draw->AddRect(startPos, maxPos, borderColor, rounding, 0, hoverBorderThickness);
    }
    else
    {
        draw->AddRectFilled(startPos, maxPos, color, rounding);
        if (hovered)
        {
            draw->AddRect(startPos, maxPos, IM_COL32(255, 255, 255, 210), rounding, 0, hoverBorderThickness);
        }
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
    SvgIconRenderer::getInstance().drawIconAt(iconName, iconPos, iconSize, color);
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

void PortPillRenderer::beginTooltip(const std::string& title) const
{
    ImGui::BeginTooltip();
    ImGui::TextUnformatted(title.c_str());
    ImGui::Spacing();
}

bool PortPillRenderer::beginTooltipTable() const
{
    return ImGui::BeginTable("##PortTooltipTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit);
}

void PortPillRenderer::renderTooltipRow(const std::string& label, const std::string& value) const
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextDisabled("%s", label.c_str());
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(value.c_str());
}

void PortPillRenderer::endTooltipTable() const
{
    ImGui::EndTable();
}

void PortPillRenderer::endTooltip(const std::string& description) const
{
    ImGui::Spacing();
    ImVec2      lineStart = ImGui::GetCursorScreenPos();
    float       lineWidth = std::max(ImGui::GetContentRegionAvail().x, tooltipMinDividerWidth);
    ImDrawList* drawList  = ImGui::GetWindowDrawList();
    ImU32       dashColor = IM_COL32(150, 158, 170, 160);
    for (float x = 0.0f; x < lineWidth; x += tooltipDashLength + tooltipDashGap)
    {
        float xEnd = std::min(x + tooltipDashLength, lineWidth);
        drawList->AddLine(ImVec2(lineStart.x + x, lineStart.y), ImVec2(lineStart.x + xEnd, lineStart.y), dashColor, 1.0f);
    }
    ImGui::Dummy(ImVec2(lineWidth, 4.0f));

    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + tooltipWrapWidth);
    ImGui::TextDisabled("%s", description.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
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
