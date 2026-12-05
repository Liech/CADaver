#include "Windows/ProjectExplorer/Cards/FaceValuesAssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Conversion/ConvertClusteringToCadWindow.h"
#include "Windows/ProjectExplorer/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraphViewModel.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

FaceValuesAssetCard::FaceValuesAssetCard() {}

FaceValuesAssetCard::~FaceValuesAssetCard() {}

void FaceValuesAssetCard::renderContextMenuItems(GatedDatabase& gatedDatabase, Windows* windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const
{
    CADacomb::GUID parentTriangulation;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn.getChild() == node.getNode())
        {
            parentTriangulation = conn.getParent();
            break;
        }
    }

    if (parentTriangulation.isEmpty())
    {
        return;
    }

    if (windows && ImGui::MenuItem("Convert to CAD..."))
    {
        windows->open("ConvertClusteringToCad");
        auto window = std::dynamic_pointer_cast<ConvertClusteringToCadWindow>(windows->get("ConvertClusteringToCad"));
        if (window)
        {
            window->setTargetAsset(parentTriangulation);
        }
    }

    if (ImGui::MenuItem("Split Clusters to Assets"))
    {
        gatedDatabase.executeAsync({
          {          "type",        "SplitClustersToAssets" },
          {       "version",                              1 },
          {     "assetGuid", parentTriangulation.toString() },
          { "componentGuid",      node.getNode().toString() }
        });
    }

    ImGui::Separator();
}
