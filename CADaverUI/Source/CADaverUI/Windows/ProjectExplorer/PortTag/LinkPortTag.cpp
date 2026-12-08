#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"

#include <imgui.h>
#include <limits>

LinkPortTag::LinkPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, const std::string& iconName, const std::string& description)
  : port(port)
  , defaultTag(port)
  , iconName(iconName)
  , description(description)
{
}

LinkPortTag::~LinkPortTag() {}

bool LinkPortTag::canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const
{
    return defaultTag.canAcceptDrop(model, targetNode, draggedNodeId, isOutput);
}

bool LinkPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode LinkPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string LinkPortTag::getModeLabel() const
{
    return "Link";
}

size_t LinkPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string LinkPortTag::getIconName() const
{
    return iconName;
}

std::string LinkPortTag::getDescription() const
{
    return description;
}

void LinkPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), iconName, gender, false, IM_COL32(128, 128, 128, 255), IM_COL32(245, 248, 252, 255));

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
        ImGui::TextDisabled("%s", description.c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool LinkPortTag::hasContextMenu(const SceneGraphNodeItem& node) const
{
    (void)node;
    return false;
}

void LinkPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const
{
    (void)gatedDatabase;
    (void)windows;
    (void)node;
}

void LinkPortTag::computeAttachBinding(GatedDatabase&        gatedDatabase,
                                       const CADacomb::GUID& parentNodeId,
                                       const CADacomb::GUID& childNodeId,
                                       std::vector<double>&  outParentParameters,
                                       glm::dmat4&           outLocalOffset) const
{
    defaultTag.computeAttachBinding(gatedDatabase, parentNodeId, childNodeId, outParentParameters, outLocalOffset);
}
