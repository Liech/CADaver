#include "Windows/ProjectExplorer/PortTag/OriginPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"

#include <imgui.h>

OriginPortTag::OriginPortTag(const std::shared_ptr<CADacomb::SceneGraph::OriginPort>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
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

void OriginPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    bool                             active = getConnections() > 0;
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "Children", gender, true, getColor(), IM_COL32(20, 22, 26, 255), !active);

    if (hovered)
    {
        pillRenderer.beginTooltip(port->getName());
        if (pillRenderer.beginTooltipTable())
        {
            pillRenderer.renderTooltipRow("Adapter", CADacomb::SceneGraph::toString(gender));
            pillRenderer.renderTooltipRow("Type", port->getType());
            pillRenderer.renderTooltipRow("Mode", "Attach");
            pillRenderer.renderTooltipRow("Status", active ? "Connected" : "Idle");
            pillRenderer.renderTooltipRow("Port", port->getClassName());
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip("Origin connector used to mount this asset onto a parent Base port.");
    }
}

void OriginPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Attach", getGatedDatabase(), windows);
}

bool OriginPortTag::hasContextMenu() const
{
    return false;
}

void OriginPortTag::renderContextMenu(Windows&) const {}
