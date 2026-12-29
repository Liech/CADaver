#include "Windows/ProjectExplorer/Cards/Resource/FaceValuesAssetCard.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"

#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"
#include <cstdio>
#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>
#include <set>
#include <vector>

FaceValuesAssetCard::FaceValuesAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

FaceValuesAssetCard::~FaceValuesAssetCard() {}

void FaceValuesAssetCard::renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const
{
    CADacomb::GUID parentTriangulation;
    {
        const ProjectReadView*           view = windows.getReadView();
        std::unique_ptr<ProjectReadView> owned;
        if (!view)
        {
            owned = gatedDatabase.getReadView();
            view  = owned.get();
        }
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = view ? view->getProject().getSceneGraph().lock() : nullptr;
        if (graph)
        {
            for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& connWeak : graph->getConnections(getId()))
            {
                std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = connWeak.lock();
                if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getChildNodeId() == getId())
                {
                    parentTriangulation = conn->getParentNodeId();
                    break;
                }
            }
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
        size_t clusterCount = 0;
        {
            const ProjectReadView*           view = windows.getReadView();
            std::unique_ptr<ProjectReadView> owned;
            if (!view)
            {
                owned = gatedDatabase.getReadView();
                view  = owned.get();
            }
            const auto* faceValues = view ? dynamic_cast<const FaceValuesResource*>(view->tryGetAsset(getId())) : nullptr;
            if (faceValues)
            {
                std::set<uint32_t> uniqueClusters(faceValues->getFaceValueIndices().begin(), faceValues->getFaceValueIndices().end());
                clusterCount = uniqueClusters.size();
            }
        }
        if (clusterCount > 0)
        {
            std::vector<Polyglot::Node> resultGuids;
            resultGuids.reserve(clusterCount);
            for (size_t i = 0; i < clusterCount; i++)
            {
                resultGuids.push_back(Polyglot::Node(CADacomb::GUID::random().toString()));
            }
            gatedDatabase.executeAsync({
              {             "type",        "SplitClustersToAssets" },
              {          "version",                              1 },
              {        "assetGuid", parentTriangulation.toString() },
              {    "componentGuid",             getId().toString() },
              { "resultAssetGuids",                    resultGuids },
              {     "deleteOrigin",                          false }
            });
        }
    }

    ImGui::Separator();
}

void FaceValuesAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string FaceValuesAssetCard::getIcon() const
{
    return "FaceValuesResource";
}

void FaceValuesAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* faceValues = dynamic_cast<const FaceValuesResource*>(readView.tryGetAsset(getId()));
    if (!faceValues)
    {
        return;
    }

    size_t faceCount  = faceValues->getFaceValueIndices().size();
    size_t valueCount = faceValues->getValues().size();
    ImGui::TextDisabled("for %s faces | %s values", CardTextFormatter::formatCount(faceCount).c_str(), CardTextFormatter::formatCount(valueCount).c_str());
}
