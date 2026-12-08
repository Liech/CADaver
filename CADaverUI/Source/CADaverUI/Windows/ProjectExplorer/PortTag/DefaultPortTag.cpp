#include "Windows/ProjectExplorer/PortTag/DefaultPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"

#include <imgui.h>
#include <limits>

DefaultPortTag::DefaultPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
  : port(port)
{
}

DefaultPortTag::~DefaultPortTag() {}

bool DefaultPortTag::canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const
{
    if (draggedNodeId == targetNode.getNode() || !model.hasNode(draggedNodeId))
    {
        return false;
    }

    const SceneGraphNodeItem&              draggedNode    = model.getNodes()[model.getNodeIndex(draggedNodeId)];
    const std::vector<SceneGraphPortItem>& candidatePorts = isOutput ? draggedNode.getInputPorts() : draggedNode.getOutputPorts();
    for (const SceneGraphPortItem& candidate : candidatePorts)
    {
        if (candidate.getType() == port->getType())
        {
            return true;
        }
    }
    return false;
}

bool DefaultPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode DefaultPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string DefaultPortTag::getModeLabel() const
{
    return "Link";
}

size_t DefaultPortTag::getConnectionLimit() const
{
    return std::numeric_limits<size_t>::max();
}

std::string DefaultPortTag::getIconName() const
{
    return "Default";
}

std::string DefaultPortTag::getDescription() const
{
    return "Connects compatible ports.";
}

void DefaultPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "Default", gender, false, IM_COL32(128, 128, 128, 255), IM_COL32(245, 248, 252, 255));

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
        ImGui::TextDisabled("%s", "Connects compatible ports.");
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

bool DefaultPortTag::hasContextMenu(const SceneGraphNodeItem& node) const
{
    (void)node;
    return false;
}

void DefaultPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const
{
    (void)gatedDatabase;
    (void)windows;
    (void)node;
}

void DefaultPortTag::computeAttachBinding(GatedDatabase&        gatedDatabase,
                                          const CADacomb::GUID& parentNodeId,
                                          const CADacomb::GUID& childNodeId,
                                          std::vector<double>&  outParentParameters,
                                          glm::dmat4&           outLocalOffset) const
{
    (void)gatedDatabase;
    (void)parentNodeId;
    (void)childNodeId;
    outParentParameters = port->getDefaultParameters();
    outLocalOffset      = glm::dmat4(1.0);
}
