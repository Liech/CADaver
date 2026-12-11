#include "Windows/ProjectExplorer/Cards/Resource/FaceValuesAssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

FaceValuesAssetCard::FaceValuesAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

FaceValuesAssetCard::~FaceValuesAssetCard() {}

void FaceValuesAssetCard::renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem&) const
{
    CADacomb::GUID parentTriangulation;
    for (const SceneGraphConnectionItem& conn : model.getConnections())
    {
        if (conn.getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn.getChild() == getId())
        {
            parentTriangulation = conn.getParent();
            break;
        }
    }

    if (parentTriangulation.isEmpty())
    {
        return;
    }

    if (ImGui::MenuItem("Convert to CAD..."))
    {
        windows.open("ConvertClusteringToCad");
        auto window = std::dynamic_pointer_cast<ConvertClusteringToCadWindow>(windows.get("ConvertClusteringToCad"));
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
          { "componentGuid",             getId().toString() }
        });
    }

    ImGui::Separator();
}

void FaceValuesAssetCard::onDoubleClick(GatedDatabase&, Windows&, const SceneGraphNodeItem&) const {}

std::string FaceValuesAssetCard::getIcon() const
{
    return "FaceValuesResource";
}
