#include "Windows/ProjectExplorer/PortTag/FixedPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"
#include <memory>

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

FixedPortTag::FixedPortTag(const std::shared_ptr<CADacomb::SceneGraph::FixedPort>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

FixedPortTag::~FixedPortTag() {}

bool FixedPortTag::isAttachPort() const
{
    return true;
}

CADacomb::SceneGraph::ConnectionMode FixedPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Attach;
}

std::string FixedPortTag::getModeLabel() const
{
    return "Attach";
}

size_t FixedPortTag::getConnectionLimit() const
{
    return 1;
}

std::string FixedPortTag::getIconName() const
{
    return "Children";
}

std::string FixedPortTag::getDescription() const
{
    return "Attaches child assets at a fixed local transformation.";
}

void FixedPortTag::render() const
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
        pillRenderer.endTooltip("Attaches child assets at a fixed local transformation.");
    }
}

void FixedPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Attach", getGatedDatabase(), windows);
}

bool FixedPortTag::hasContextMenu() const
{
    return true;
}

void FixedPortTag::renderContextMenu(Windows& windows) const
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
