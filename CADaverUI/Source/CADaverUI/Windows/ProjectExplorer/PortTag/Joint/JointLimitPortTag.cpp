#include "Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"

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

JointLimitPortTag::JointLimitPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

JointLimitPortTag::~JointLimitPortTag() {}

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
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "JointLimit", gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip("Links hard and soft angular/linear axis limits to this joint.");
    }
}

void JointLimitPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool JointLimitPortTag::hasContextMenu() const
{
    return true;
}

void JointLimitPortTag::renderContextMenu(Windows& windows) const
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

    if (ImGui::MenuItem("Add Joint Limit"))
    {
        windows.enqueue({
          {          "type",                  "CreateJointLimit" },
          {       "version",                                   1 },
          {     "assetGuid", CADacomb::GUID::random().toString() },
          {          "name",                        "JointLimit" },
          {          "axis",                          "AngularZ" },
          {      "hardMode",                           "Limited" },
          {       "hardMin",                                -1.0 },
          {       "hardMax",                                 1.0 },
          {   "softEnabled",                               false },
          {       "softMin",                                -0.5 },
          {       "softMax",                                 0.5 },
          { "softStiffness",                                20.0 },
          {   "softDamping",                                 2.0 },
          {      "friction",                                 0.0 },
          {        "target",                           nodeIdStr }
        });
    }
}
