#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Curve/CurvePort.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"
#include <memory>

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

CurvePortTag::CurvePortTag(const std::shared_ptr<CurvePort>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

CurvePortTag::~CurvePortTag() {}

bool CurvePortTag::isAttachPort() const
{
    return true;
}

CADacomb::SceneGraph::ConnectionMode CurvePortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Attach;
}

std::string CurvePortTag::getModeLabel() const
{
    return "Attach";
}

size_t CurvePortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string CurvePortTag::getIconName() const
{
    return "Children";
}

std::string CurvePortTag::getDescription() const
{
    return "Attaches child assets along the curve by arc-length progress and axial twist.";
}

void CurvePortTag::render() const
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
            pillRenderer.renderTooltipRow("Parameters", "Progress [0..1], Twist (rad)");
            pillRenderer.endTooltipTable();
        }
        pillRenderer.endTooltip("Attaches child assets along the curve by arc-length progress and axial twist.");
    }
}

void CurvePortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Attach", getGatedDatabase(), windows);
}

bool CurvePortTag::hasContextMenu() const
{
    return true;
}

void CurvePortTag::renderContextMenu(Windows& windows) const
{
    CADacomb::GUID nodeId;
    {
        std::unique_ptr<ProjectReadView>                        readView = getGatedDatabase().getReadView();
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = readView ? readView->getProject().getSceneGraph().lock() : nullptr;
        if (graph)
        {
            nodeId = graph->getPortOwner(port->getId());
        }
    }
    if (nodeId.isEmpty())
    {
        return;
    }

    if (ImGui::MenuItem("Add Node"))
    {
        windows.enqueue({
          {      "type",                        "CreateNode" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                              "Node" },
          {    "parent",                   nodeId.toString() }
        });
    }

    if (ImGui::MenuItem("Add Note"))
    {
        windows.enqueue({
          {      "type",                    "CreateTextNote" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                              "Note" },
          {      "text",                                  "" },
          {    "parent",                   nodeId.toString() }
        });
    }

    if (ImGui::MenuItem("Add Joint"))
    {
        windows.enqueue({
          {      "type",                       "CreateJoint" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                             "Joint" },
          {    "preset",                             "Hinge" },
          { "swingType",                           "Pyramid" },
          {    "parent",                   nodeId.toString() }
        });
    }
}
