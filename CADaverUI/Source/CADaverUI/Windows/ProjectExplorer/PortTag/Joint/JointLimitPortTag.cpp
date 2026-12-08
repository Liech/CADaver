#include "Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/Joint/JointLimitEditWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <limits>
#include <memory>
#include <nlohmann/json.hpp>

JointLimitPortTag::JointLimitPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
  , defaultTag(port)
{
}

JointLimitPortTag::~JointLimitPortTag() {}

bool JointLimitPortTag::canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const
{
    return defaultTag.canAcceptDrop(model, targetNode, draggedNodeId, isOutput);
}

bool JointLimitPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode JointLimitPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string JointLimitPortTag::getModeLabel() const
{
    return "Link";
}

size_t JointLimitPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string JointLimitPortTag::getIconName() const
{
    return "JointLimit";
}

std::string JointLimitPortTag::getDescription() const
{
    return "Links hard and soft angular/linear axis limits to this joint.";
}

void JointLimitPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "JointLimit", gender, false, IM_COL32(128, 128, 128, 255), IM_COL32(245, 248, 252, 255));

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
        ImGui::TextDisabled("%s", "Links hard and soft angular/linear axis limits to this joint.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool JointLimitPortTag::hasContextMenu(const SceneGraphNodeItem& node) const
{
    (void)node;
    return true;
}

void JointLimitPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const
{
    if (ImGui::MenuItem("Add Joint Limit..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {          "type",        "CreateJointLimit" },
                                    {       "version",                         1 },
                                    {          "name",              "JointLimit" },
                                    {          "axis",                "AngularZ" },
                                    {      "hardMode",                 "Limited" },
                                    {       "hardMin",                      -1.0 },
                                    {       "hardMax",                       1.0 },
                                    {   "softEnabled",                     false },
                                    {       "softMin",                      -0.5 },
                                    {       "softMax",                       0.5 },
                                    { "softStiffness",                      20.0 },
                                    {   "softDamping",                       2.0 },
                                    {      "friction",                       0.0 },
                                    {        "target", node.getNode().toString() }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateJointLimit")
        {
            windows.open("JointLimitEdit");
            auto editWindow = std::dynamic_pointer_cast<JointLimitEditWindow>(windows.get("JointLimitEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}

void JointLimitPortTag::computeAttachBinding(GatedDatabase&        gatedDatabase,
                                             const CADacomb::GUID& parentNodeId,
                                             const CADacomb::GUID& childNodeId,
                                             std::vector<double>&  outParentParameters,
                                             glm::dmat4&           outLocalOffset) const
{
    defaultTag.computeAttachBinding(gatedDatabase, parentNodeId, childNodeId, outParentParameters, outLocalOffset);
}
