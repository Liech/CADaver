#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointMotorEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

JointMotorPortTag::JointMotorPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
  , defaultTag(port)
{
}

JointMotorPortTag::~JointMotorPortTag() {}

bool JointMotorPortTag::canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const
{
    return defaultTag.canAcceptDrop(model, targetNode, draggedNodeId, isOutput);
}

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
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "JointMotor", gender, false, IM_COL32(128, 128, 128, 255), IM_COL32(245, 248, 252, 255));

    if (hovered)
    {
        ImGui::BeginTooltip();
        ImGui::TextUnformatted(port->getName().c_str());
        ImGui::Spacing();
        if (ImGui::BeginTable("##PortTooltipTable", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit))
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Adapter");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(CADacomb::SceneGraph::toString(gender).c_str());

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Type");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(port->getType().c_str());

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Mode");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Link");

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Port");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(port->getClassName().c_str());

            ImGui::EndTable();
        }
        ImGui::Spacing();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 240.0f);
        ImGui::TextDisabled("%s", "Links a motorized actuator configuration to this joint.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool JointMotorPortTag::hasContextMenu(const SceneGraphNodeItem& node) const
{
    (void)node;
    return true;
}

void JointMotorPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const
{
    if (ImGui::MenuItem("Add Joint Motor..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {           "type",        "CreateJointMotor" },
                                    {        "version",                         1 },
                                    {           "name",              "JointMotor" },
                                    {           "axis",                "AngularZ" },
                                    {           "mode",                "Position" },
                                    { "targetPosition",                       0.0 },
                                    { "targetVelocity",                       0.0 },
                                    {      "stiffness",                     100.0 },
                                    {        "damping",                      10.0 },
                                    {       "maxForce",                    1000.0 },
                                    {         "target", node.getNode().toString() }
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

void JointMotorPortTag::computeAttachBinding(GatedDatabase&        gatedDatabase,
                                             const CADacomb::GUID& parentNodeId,
                                             const CADacomb::GUID& childNodeId,
                                             std::vector<double>&  outParentParameters,
                                             glm::dmat4&           outLocalOffset) const
{
    defaultTag.computeAttachBinding(gatedDatabase, parentNodeId, childNodeId, outParentParameters, outLocalOffset);
}
