#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"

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
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

JointMotorPortTag::JointMotorPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

JointMotorPortTag::~JointMotorPortTag() {}

bool JointMotorPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode JointMotorPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string JointMotorPortTag::getModeLabel() const
{
    return "Link";
}

size_t JointMotorPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string JointMotorPortTag::getIconName() const
{
    return "JointMotor";
}

std::string JointMotorPortTag::getDescription() const
{
    return "Links a motorized actuator configuration to this joint.";
}

void JointMotorPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "JointMotor", gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip("Links a motorized actuator configuration to this joint.");
    }
}

void JointMotorPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool JointMotorPortTag::hasContextMenu() const
{
    return true;
}

void JointMotorPortTag::renderContextMenu(Windows& windows) const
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

    if (ImGui::MenuItem("Add Joint Motor"))
    {
        windows.enqueue({
          {           "type",                  "CreateJointMotor" },
          {        "version",                                   1 },
          {      "assetGuid", CADacomb::GUID::random().toString() },
          {           "name",                        "JointMotor" },
          {           "axis",                          "AngularZ" },
          {           "mode",                          "Position" },
          { "targetPosition",                                 0.0 },
          { "targetVelocity",                                 0.0 },
          {      "stiffness",                               100.0 },
          {        "damping",                                10.0 },
          {       "maxForce",                              1000.0 },
          {         "target",                           nodeIdStr }
        });
    }
}
