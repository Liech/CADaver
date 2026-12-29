#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/Conversion/Cad/DefaultCadConversion.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

ConvertClusteringToCadWindow::ConvertClusteringToCadWindow()
  : assetComboBox("Triangulation")
{
}

ConvertClusteringToCadWindow::~ConvertClusteringToCadWindow() {}

std::string ConvertClusteringToCadWindow::getType() const
{
    return "ConvertClusteringToCad";
}

std::string ConvertClusteringToCadWindow::getDescription() const
{
    return "Window: ConvertClusteringToCad\n"
           "Title: Convert Clustering to CAD\n"
           "Purpose: Non-modal dialog for converting a clustered Triangulation asset into a CadAsset.\n\n"
           "Parameters:\n"
           "  - Target Asset: Clustered Triangulation asset\n"
           "  - Planarity Tolerance: Maximum vertex-to-plane deviation\n"
           "  - Boundary Simplify Tolerance: Chord tolerance for boundary chain simplification\n"
           "  - Stitch Tolerance: Edge stitching tolerance\n"
           "  - Try Make Solid: Attempt to stitch faces into a closed solid\n\n"
           "Dispatched Command: ConvertClusteringToCad (async)";
}

void ConvertClusteringToCadWindow::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(460.0f, 250.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Convert Clustering to CAD"))
    {
        handleEscapeClose();

        (getReadView() ? assetComboBox.render(*getReadView()) : assetComboBox.render(getGatedDatabase()));
        renderComponentComboBox();

        ImGui::InputFloat("Planarity Tolerance", &planarityTolerance, 0.0001f, 0.01f, "%.6f");
        ImGui::InputFloat("Boundary Simplify Tolerance", &boundarySimplifyTolerance, 0.0001f, 0.01f, "%.6f");
        ImGui::InputFloat("Stitch Tolerance", &stitchTolerance, 0.0001f, 0.01f, "%.6f");
        ImGui::Checkbox("Try Make Solid", &tryMakeSolid);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool canConvert = !assetComboBox.getSelectedGuid().isEmpty() && (!selectedComponentGuid.isEmpty() || useDefaultClustering);
        ImGui::BeginDisabled(!canConvert);
        if (ImGui::Button("Convert", ImVec2(120.0f, 0.0f)))
        {
            executeConvert();
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(120.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

void ConvertClusteringToCadWindow::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
    selectedComponentGuid = CADacomb::GUID();
    useDefaultClustering  = false;
}

void ConvertClusteringToCadWindow::startDefault(const CADacomb::GUID& assetGuid)
{
    if (CommandSequencer* sequencer = getWindows().getSequencer())
    {
        DefaultCadConversion::start(getGatedDatabase(), *sequencer, getDefer(), assetGuid);
    }
}

void ConvertClusteringToCadWindow::createDefaultClustering()
{
    CADacomb::GUID selectedGuid = assetComboBox.getSelectedGuid();
    if (!hasGatedDatabase() || !hasDefer() || selectedGuid.isEmpty())
    {
        return;
    }

    Windows* win = &getWindows();
    getDefer().defer(
      [win, selectedGuid]()
      {
          Polyglot::Node command = {
              {                    "type",                   "ClusterByNormal" },
              {                 "version",                                   1 },
              {         "resultAssetGuid", CADacomb::GUID::random().toString() },
              {               "assetGuid",             selectedGuid.toString() },
              { "neighborThresholdActive",                                true },
              {       "neighborThreshold",                                30.0 },
              {  "overallThresholdActive",                               false },
              {        "overallThreshold",                                45.0 },
              {            "withoutHoles",                               false },
              {                    "name",                   "Normal Clusters" }
          };
          win->executeAsync(command);
      });
}

void ConvertClusteringToCadWindow::renderComponentComboBox()
{
    CADacomb::GUID selectedAssetGuid = assetComboBox.getSelectedGuid();
    if (!hasGatedDatabase() || selectedAssetGuid.isEmpty())
    {
        selectedComponentGuid = CADacomb::GUID();
        useDefaultClustering  = false;
        ImGui::BeginDisabled();
        if (ImGui::BeginCombo("Clustering", "No asset selected"))
        {
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        return;
    }

    std::vector<std::pair<CADacomb::GUID, std::string>> matchingComponents;
    {
        const ProjectReadView*           view = getReadView();
        std::unique_ptr<ProjectReadView> owned;
        if (!view)
        {
            owned = getGatedDatabase().getReadView();
            view  = owned.get();
        }
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = view ? view->getProject().getSceneGraph().lock() : nullptr;
        if (graph)
        {
            for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& connWeak : graph->getConnections(selectedAssetGuid))
            {
                std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = connWeak.lock();
                if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link || conn->getParentNodeId() != selectedAssetGuid)
                {
                    continue;
                }
                const Asset* compAsset = view->tryGetAsset(conn->getChildNodeId());
                if (compAsset && compAsset->getType() == "FaceValues")
                {
                    std::string compName = compAsset->getName();
                    if (compName.empty())
                    {
                        compName = compAsset->getId().toString();
                    }
                    matchingComponents.emplace_back(compAsset->getId(), compName);
                }
            }
        }
    }

    if (matchingComponents.empty())
    {
        useDefaultClustering  = true;
        selectedComponentGuid = CADacomb::GUID();
        if (ImGui::BeginCombo("Clustering", "<Default Clustering>"))
        {
            if (ImGui::Selectable("<Default Clustering>", true))
            {
                useDefaultClustering = true;
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        if (ImGui::Button("Create Default Clustering"))
        {
            createDefaultClustering();
        }
        return;
    }

    int currentIdx = -1;
    if (useDefaultClustering)
    {
        currentIdx = 0;
    }
    else
    {
        for (size_t i = 0; i < matchingComponents.size(); i++)
        {
            if (matchingComponents[i].first == selectedComponentGuid)
            {
                currentIdx = static_cast<int>(i) + 1;
                break;
            }
        }
    }

    if (currentIdx < 0)
    {
        currentIdx            = 1;
        useDefaultClustering  = false;
        selectedComponentGuid = matchingComponents.front().first;
    }

    std::string previewLabel = (currentIdx == 0) ? "<Default Clustering>" : matchingComponents[static_cast<size_t>(currentIdx - 1)].second;
    if (ImGui::BeginCombo("Clustering", previewLabel.c_str()))
    {
        bool isDefaultSelected = (currentIdx == 0);
        if (ImGui::Selectable("<Default Clustering>", isDefaultSelected))
        {
            useDefaultClustering  = true;
            selectedComponentGuid = CADacomb::GUID();
        }
        if (isDefaultSelected)
        {
            ImGui::SetItemDefaultFocus();
        }

        for (size_t i = 0; i < matchingComponents.size(); i++)
        {
            bool isSelected = (currentIdx == static_cast<int>(i) + 1);
            if (ImGui::Selectable(matchingComponents[i].second.c_str(), isSelected))
            {
                useDefaultClustering  = false;
                selectedComponentGuid = matchingComponents[i].first;
            }
            if (isSelected)
            {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    if (ImGui::Button("Create Default Clustering"))
    {
        createDefaultClustering();
    }
}

void ConvertClusteringToCadWindow::executeConvert()
{
    CADacomb::GUID selectedGuid = assetComboBox.getSelectedGuid();
    if (!hasGatedDatabase() || !hasDefer() || selectedGuid.isEmpty())
    {
        return;
    }

    if (useDefaultClustering || selectedComponentGuid.isEmpty())
    {
        startDefault(selectedGuid);
        return;
    }

    Windows*       win          = &getWindows();
    CADacomb::GUID compGuid     = selectedComponentGuid;
    double         planarityTol = static_cast<double>(planarityTolerance);
    double         simplifyTol  = static_cast<double>(boundarySimplifyTolerance);
    double         stitchTol    = static_cast<double>(stitchTolerance);
    bool           makeSolid    = tryMakeSolid;

    getDefer().defer(
      [win, selectedGuid, compGuid, planarityTol, simplifyTol, stitchTol, makeSolid]()
      {
          Polyglot::Node command = {
              {                      "type",            "ConvertClusteringToCad" },
              {                   "version",                                   1 },
              {           "resultAssetGuid", CADacomb::GUID::random().toString() },
              {                 "assetGuid",             selectedGuid.toString() },
              {             "componentGuid",                 compGuid.toString() },
              {        "planarityTolerance",                        planarityTol },
              { "boundarySimplifyTolerance",                         simplifyTol },
              {           "stitchTolerance",                           stitchTol },
              {              "tryMakeSolid",                           makeSolid }
          };
          win->executeAsync(command);
      });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertClusteringToCadWindow/TypeAndOpenState")
{
    ConvertClusteringToCadWindow window;
    CHECK(window.getType() == "ConvertClusteringToCad");
    CHECK(!window.isOpen());
    window.open();
    CHECK(window.isOpen());
    window.close();
    CHECK(!window.isOpen());
}
#endif
