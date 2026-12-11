#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"

#include <imgui.h>
#include <limits>

LinkPortTag::LinkPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, const std::string& iconName, const std::string& description)
  : port(port)
  , iconName(iconName)
  , description(description)
{
}

LinkPortTag::~LinkPortTag() {}

bool LinkPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode LinkPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string LinkPortTag::getModeLabel() const
{
    return "Link";
}

size_t LinkPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string LinkPortTag::getIconName() const
{
    return iconName;
}

std::string LinkPortTag::getDescription() const
{
    return description;
}

ImU32 LinkPortTag::getColor() const
{
    return getColorFromRegistry(port->getType());
}

void LinkPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), iconName, gender, false, getColor(), IM_COL32(245, 248, 252, 255));

    if (hovered)
    {
        pillRenderer.beginTooltip(port->getName());
        if (pillRenderer.beginTooltipTable())
        {
            pillRenderer.renderTooltipRow("Adapter", CADacomb::SceneGraph::toString(gender));
            pillRenderer.renderTooltipRow("Type", port->getType());
            pillRenderer.renderTooltipRow("Mode", "Link");
            pillRenderer.renderTooltipRow("Port", port->getClassName());
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip(description);
    }
}

void LinkPortTag::handleDragDrop(GatedDatabase& gatedDatabase) const
{
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENEGRAPH_NODE"))
        {
            std::string draggedNodeId(static_cast<const char*>(payload->Data));
            gatedDatabase.execute({
              {    "type",      "ConnectNodeToPort" },
              { "version",                        1 },
              {    "port", port->getId().toString() },
              {    "node",            draggedNodeId },
              {    "mode",                   "Link" }
            });
        }
        ImGui::EndDragDropTarget();
    }
}

bool LinkPortTag::hasContextMenu() const
{
    return false;
}

void LinkPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
{
    (void)gatedDatabase;
    (void)windows;
}
