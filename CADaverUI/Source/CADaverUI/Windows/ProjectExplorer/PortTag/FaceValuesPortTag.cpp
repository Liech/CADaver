#include "Windows/ProjectExplorer/PortTag/FaceValuesPortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/Geometry/CalculateConnectedComponentsWindow.h"
#include "Windows/Geometry/ClusterByNormalWindow.h"
#include "Windows/ProjectExplorer/PortPillRenderer.h"
#include "Windows/Windows.h"
#include <memory>

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

FaceValuesPortTag::FaceValuesPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : PortTag(port, gatedDatabase, readView)
  , port(port)
{
}

FaceValuesPortTag::~FaceValuesPortTag() {}

bool FaceValuesPortTag::isAttachPort() const
{
    return false;
}

CADacomb::SceneGraph::ConnectionMode FaceValuesPortTag::getConnectionMode() const
{
    return CADacomb::SceneGraph::ConnectionMode::Link;
}

std::string FaceValuesPortTag::getModeLabel() const
{
    return "Link";
}

size_t FaceValuesPortTag::getConnectionLimit() const
{
    return 1;
}

std::string FaceValuesPortTag::getIconName() const
{
    return "FaceValuesResource";
}

std::string FaceValuesPortTag::getDescription() const
{
    return "Links per-face metadata or clustering values to this mesh.";
}

void FaceValuesPortTag::render() const
{
    CADacomb::SceneGraph::PortGender gender = port->getGender();
    PortPillRenderer                 pillRenderer(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos());
    bool                             hovered = pillRenderer.drawPill(port->getId().toString(), "FaceValuesResource", gender, false, getColor(), IM_COL32(245, 248, 252, 255));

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
        pillRenderer.endTooltip("Links per-face metadata or clustering values to this mesh.");
    }
}

void FaceValuesPortTag::handleDragDrop(Windows& windows) const
{
    PortPillRenderer::handleDragDrop(port, "Link", getGatedDatabase(), windows);
}

bool FaceValuesPortTag::hasContextMenu() const
{
    return true;
}

void FaceValuesPortTag::renderContextMenu(Windows& windows) const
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

    if (ImGui::MenuItem("Calculate Connected Components..."))
    {
        windows.open("CalculateConnectedComponents");
        auto window = std::dynamic_pointer_cast<CalculateConnectedComponentsWindow>(windows.get("CalculateConnectedComponents"));
        if (window)
        {
            window->setTargetAsset(nodeId);
        }
    }

    if (ImGui::MenuItem("Cluster by Normal..."))
    {
        windows.open("ClusterByNormal");
        auto window = std::dynamic_pointer_cast<ClusterByNormalWindow>(windows.get("ClusterByNormal"));
        if (window)
        {
            window->setTargetAsset(nodeId);
        }
    }
}
