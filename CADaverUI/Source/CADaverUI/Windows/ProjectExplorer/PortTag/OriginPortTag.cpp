#include "Windows/ProjectExplorer/PortTag/OriginPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"

#include <imgui.h>

OriginPortTag::OriginPortTag(const std::shared_ptr<CADacomb::SceneGraph::OriginPort>& port)
  : port(port)
{
}

OriginPortTag::~OriginPortTag() {}

bool OriginPortTag::isAttachPort() const
{
    return true;
}

CADacomb::SceneGraph::ConnectionMode OriginPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Attach;
}

std::string OriginPortTag::getModeLabel() const
{
    return "Attach";
}

size_t OriginPortTag::getConnectionLimit() const
{
    return 1;
}

std::string OriginPortTag::getIconName() const
{
    return "Children";
}

std::string OriginPortTag::getDescription() const
{
    return "Origin connector used to mount this asset onto a parent Base port.";
}

ImU32 OriginPortTag::getColor() const
{
    return getColorFromRegistry(port->getType());
}

void OriginPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "Children", gender, true, getColor(), IM_COL32(20, 22, 26, 255));

    if (hovered)
    {
        pillRenderer.beginTooltip(port->getName());
        if (pillRenderer.beginTooltipTable())
        {
            pillRenderer.renderTooltipRow("Adapter", CADacomb::SceneGraph::toString(gender));
            pillRenderer.renderTooltipRow("Type", port->getType());
            pillRenderer.renderTooltipRow("Mode", "Attach");
            pillRenderer.renderTooltipRow("Port", port->getClassName());
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip("Origin connector used to mount this asset onto a parent Base port.");
    }
}

void OriginPortTag::handleDragDrop(GatedDatabase& gatedDatabase) const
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
              {    "mode",                 "Attach" }
            });
        }
        ImGui::EndDragDropTarget();
    }
}

bool OriginPortTag::hasContextMenu() const
{
    return false;
}

void OriginPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
{
    (void)gatedDatabase;
    (void)windows;
}
