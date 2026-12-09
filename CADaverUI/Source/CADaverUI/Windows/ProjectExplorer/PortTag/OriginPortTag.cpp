#include "Windows/ProjectExplorer/PortTag/OriginPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"

#include <imgui.h>

OriginPortTag::OriginPortTag(const std::shared_ptr<CADacomb::SceneGraph::OriginPort>& port)
  : port(port)
{
}

OriginPortTag::~OriginPortTag() {}

bool OriginPortTag::isAttachPort() const
{
    return true;
}

CADacomb::SceneGraph::ConnectionMode OriginPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Attach;
}

std::string OriginPortTag::getModeLabel() const
{
    return "Attach";
}

size_t OriginPortTag::getConnectionLimit() const
{
    return 1;
}

std::string OriginPortTag::getIconName() const
{
    return "Children";
}

std::string OriginPortTag::getDescription() const
{
    return "Origin connector used to mount this asset onto a parent Base port.";
}

void OriginPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "Children", gender, true, IM_COL32(100, 160, 220, 255), IM_COL32(20, 22, 26, 255));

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
            ImGui::TextUnformatted("Attach");

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("Port");
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(port->getClassName().c_str());

            ImGui::EndTable();
        }
        ImGui::Spacing();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 240.0f);
        ImGui::TextDisabled("%s", "Origin connector used to mount this asset onto a parent Base port.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool OriginPortTag::hasContextMenu() const
{
    return false;
}

void OriginPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
{
    (void)gatedDatabase;
    (void)windows;
}
