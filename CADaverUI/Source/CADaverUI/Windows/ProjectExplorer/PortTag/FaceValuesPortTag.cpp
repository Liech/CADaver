#include "Windows/ProjectExplorer/PortTag/FaceValuesPortTag.h"

#include "Windows/Geometry/CalculateConnectedComponentsWindow.h"
#include "Windows/Geometry/ClusterByNormalWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

FaceValuesPortTag::FaceValuesPortTag()
  : LinkPortTag("FaceValuesResource", "Links per-face metadata or clustering values to this mesh.")
{
}

FaceValuesPortTag::~FaceValuesPortTag() {}

bool FaceValuesPortTag::hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)node;
    (void)port;
    return true;
}

void FaceValuesPortTag::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const
{
    (void)gatedDatabase;
    (void)port;
    const CADacomb::GUID& nodeId = node.getNode();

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
