#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointBreakEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

JointBreakPortTag::JointBreakPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
  , defaultTag(port)
{
}

JointBreakPortTag::~JointBreakPortTag() {}

bool JointBreakPortTag::canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const
{
    return defaultTag.canAcceptDrop(model, targetNode, draggedNodeId, isOutput);
}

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
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "JointBreak", gender, false, IM_COL32(128, 128, 128, 255), IM_COL32(245, 248, 252, 255));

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
        ImGui::TextDisabled("%s", "Links force/torque breaking thresholds to this joint.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool JointBreakPortTag::hasContextMenu(const SceneGraphNodeItem& node) const
{
    (void)node;
    return true;
}

void JointBreakPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const
{
    if (ImGui::MenuItem("Add Joint Break..."))
    {
        nlohmann::json result =
          gatedDatabase
            .execute({
              {      "type",        "CreateJointBreak" },
              {   "version",                         1 },
              {      "name",              "JointBreak" },
              {   "enabled",                      true },
              {  "maxForce",                     500.0 },
              { "maxTorque",                     100.0 },
              {    "target", node.getNode().toString() }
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

void JointBreakPortTag::computeAttachBinding(GatedDatabase&        gatedDatabase,
                                             const CADacomb::GUID& parentNodeId,
                                             const CADacomb::GUID& childNodeId,
                                             std::vector<double>&  outParentParameters,
                                             glm::dmat4&           outLocalOffset) const
{
    defaultTag.computeAttachBinding(gatedDatabase, parentNodeId, childNodeId, outParentParameters, outLocalOffset);
}
