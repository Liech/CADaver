#include "Windows/ProjectExplorer/PortTag/Geometry/SoftBodyPortTag.h"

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
#include <memory>
#include <nlohmann/json.hpp>

SoftBodyPortTag::SoftBodyPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

SoftBodyPortTag::~SoftBodyPortTag() {}

bool SoftBodyPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode SoftBodyPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string SoftBodyPortTag::getModeLabel() const
{
    return "Link";
}

size_t SoftBodyPortTag::getConnectionLimit() const
{
    return 1;
}

std::string SoftBodyPortTag::getIconName() const
{
    return "SoftBodyResource";
}

std::string SoftBodyPortTag::getDescription() const
{
    return "Links a SoftBody simulation resource to this triangulation asset.";
}

void SoftBodyPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), getIconName(), gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip(getDescription());
    }
}

void SoftBodyPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool SoftBodyPortTag::hasContextMenu() const
{
    return port->getGender() != CADacomb::SceneGraph::PortGender::Male;
}

void SoftBodyPortTag::renderContextMenu(Windows& windows) const
{
    CADacomb::GUID nodeId;
    {
        std::unique_ptr<ProjectReadView>                        readView = getGatedDatabase().getReadView();
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph    = readView ? readView->getProject().getSceneGraph().lock() : nullptr;
        if (graph)
        {
            nodeId = graph->getPortOwner(port->getId());
        }
    }
    if (nodeId.isEmpty())
    {
        return;
    }

    if (ImGui::MenuItem("Add SoftBody"))
    {
        windows.enqueue({
          {               "type",                    "CreateSoftBody" },
          {            "version",                                   1 },
          {          "assetGuid", CADacomb::GUID::random().toString() },
          {               "name",                          "SoftBody" },
          {               "mode",                        "Volumetric" },
          {               "mass",                                 1.0 },
          {           "pressure",                              2000.0 },
          {     "edgeCompliance",                              0.0001 },
          {     "bendCompliance",                               0.001 },
          {   "volumeCompliance",                              0.0002 },
          { "internalResolution",                                   5 },
          {            "damping",                                0.25 },
          {           "friction",                                 0.4 },
          {        "restitution",                                 0.0 },
          {   "solverIterations",                                  12 },
          {             "target",                   nodeId.toString() }
        });
    }
}
