#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointBreakPortTag::JointBreakPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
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

ImU32 JointBreakPortTag::getColor() const
{
    return getColorFromRegistry(port->getType());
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

void JointBreakPortTag::handleDragDrop(GatedDatabase& gatedDatabase) const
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

bool JointBreakPortTag::hasContextMenu() const
{
    return true;
}

void JointBreakPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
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

    if (ImGui::MenuItem("Add Joint Break..."))
    {
        nlohmann::json result =
          gatedDatabase
            .execute({
              {      "type", "CreateJointBreak" },
              {   "version",                  1 },
              {      "name",       "JointBreak" },
              {   "enabled",               true },
              {  "maxForce",              500.0 },
              { "maxTorque",              100.0 },
              {    "target",          nodeIdStr }
        })
            .toJson();
        if (result.at("type").get<std::string>() == "CreateJointBreak")
        {
            windows.open("JointBreakEdit");
            auto editWindow = std::dynamic_pointer_cast<JointBreakEditWindow>(windows.get("JointBreakEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}
