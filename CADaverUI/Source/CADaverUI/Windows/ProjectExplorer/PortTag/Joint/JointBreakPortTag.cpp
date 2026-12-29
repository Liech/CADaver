#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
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

JointBreakPortTag::JointBreakPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

JointBreakPortTag::~JointBreakPortTag() {}

bool JointBreakPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode JointBreakPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string JointBreakPortTag::getModeLabel() const
{
    return "Link";
}

size_t JointBreakPortTag::getConnectionLimit() const
{
    return 1;
}

std::string JointBreakPortTag::getIconName() const
{
    return "JointBreak";
}

std::string JointBreakPortTag::getDescription() const
{
    return "Links force/torque breaking thresholds to this joint.";
}

void JointBreakPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "JointBreak", gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip("Links force/torque breaking thresholds to this joint.");
    }
}

void JointBreakPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool JointBreakPortTag::hasContextMenu() const
{
    return true;
}

void JointBreakPortTag::renderContextMenu(Windows& windows) const
{
    CADacomb::GUID ownerNodeId;
    {
        std::unique_ptr<ProjectReadView>                        readView = getGatedDatabase().getReadView();
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = readView ? readView->getProject().getSceneGraph().lock() : nullptr;
        if (graph)
        {
            ownerNodeId = graph->getPortOwner(port->getId());
        }
    }
    if (ownerNodeId.isEmpty())
    {
        return;
    }
    std::string nodeIdStr = ownerNodeId.toString();

    if (ImGui::MenuItem("Add Joint Break"))
    {
        windows.enqueue({
          {      "type",                  "CreateJointBreak" },
          {   "version",                                   1 },
          { "assetGuid", CADacomb::GUID::random().toString() },
          {      "name",                        "JointBreak" },
          {   "enabled",                                true },
          {  "maxForce",                               500.0 },
          { "maxTorque",                               100.0 },
          {    "target",                           nodeIdStr }
        });
    }
}
