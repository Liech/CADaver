#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

JointMotorPortTag::JointMotorPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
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

ImU32 JointMotorPortTag::getColor() const
{
    return getColorFromRegistry(port->getType());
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

void JointMotorPortTag::handleDragDrop(GatedDatabase& gatedDatabase) const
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

bool JointMotorPortTag::hasContextMenu() const
{
    return true;
}

void JointMotorPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
{
    nlohmann::json ownerRes = gatedDatabase
                                .execute({
                                  {    "type",           "GetPortOwner" },
                                  { "version",                        1 },
                                  {    "port", port->getId().toString() }
    })
                                .toJson();
    if (ownerRes.at("type").get<std::string>() != "GetPortOwner")
    {
        return;
    }
    std::string nodeIdStr = ownerRes.at("node").get<std::string>();

    if (ImGui::MenuItem("Add Joint Motor..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {           "type", "CreateJointMotor" },
                                    {        "version",                  1 },
                                    {           "name",       "JointMotor" },
                                    {           "axis",         "AngularZ" },
                                    {           "mode",         "Position" },
                                    { "targetPosition",                0.0 },
                                    { "targetVelocity",                0.0 },
                                    {      "stiffness",              100.0 },
                                    {        "damping",               10.0 },
                                    {       "maxForce",             1000.0 },
                                    {         "target",          nodeIdStr }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateJointMotor")
        {
            windows.open("JointMotorEdit");
            auto editWindow = std::dynamic_pointer_cast<JointMotorEditWindow>(windows.get("JointMotorEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}
