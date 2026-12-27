#include "Windows/ProjectExplorer/PortTag/Gradient/GradientPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <nlohmann/json.hpp>

GradientPortTag::GradientPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

GradientPortTag::~GradientPortTag() {}

bool GradientPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode GradientPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string GradientPortTag::getModeLabel() const
{
    return "Link";
}

size_t GradientPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string GradientPortTag::getIconName() const
{
    return "Gradient";
}

std::string GradientPortTag::getDescription() const
{
    return "Links a Gradient scalar curve resource.";
}

void GradientPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), getIconName(), gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip(getDescription());
    }
}

void GradientPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool GradientPortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void GradientPortTag::renderContextMenu(Windows& windows) const
{
    if (ImGui::MenuItem("Add Gradient"))
    {
        std::string    newAssetId = CADacomb::GUID::random().toString();
        nlohmann::json stopsJson  = nlohmann::json::array({
          { { "position", 0.0 }, { "value", 0.0 } },
          { { "position", 1.0 }, { "value", 1.0 } }
        });
        windows.enqueue({
          {          "type",          "CreateGradient" },
          {       "version",                         1 },
          {     "assetGuid",                newAssetId },
          {          "name",                "Gradient" },
          { "interpolation",                  "Linear" },
          {         "stops", Polyglot::Node(stopsJson) }
        });
        windows.enqueue({
          {    "type",      "ConnectNodeToPort" },
          { "version",                        1 },
          {    "port", port->getId().toString() },
          {    "node",               newAssetId },
          {    "mode",                   "Link" }
        });
    }
}
