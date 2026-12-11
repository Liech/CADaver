#include "Windows/ProjectExplorer/PortTag/DefaultPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"

#include <imgui.h>
#include <limits>

DefaultPortTag::DefaultPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
{
}

DefaultPortTag::~DefaultPortTag() {}

bool DefaultPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode DefaultPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string DefaultPortTag::getModeLabel() const
{
    return "Link";
}

size_t DefaultPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string DefaultPortTag::getIconName() const
{
    return "Default";
}

std::string DefaultPortTag::getDescription() const
{
    return "Connects compatible ports.";
}

ImU32 DefaultPortTag::getColor() const
{
    return getColorFromRegistry(port->getType());
}

void DefaultPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "Default", gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip("Connects compatible ports.");
    }
}

void DefaultPortTag::handleDragDrop(GatedDatabase& gatedDatabase) const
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

bool DefaultPortTag::hasContextMenu() const
{
    return false;
}

void DefaultPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
{
    (void)gatedDatabase;
    (void)windows;
}
