#include "Windows/Geometry/CalculateConnectedComponentsWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Windows/Windows.h"

#include <chrono>
#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>
#include <set>
#include <vector>

CalculateConnectedComponentsWindow::CalculateConnectedComponentsWindow()
  : assetComboBox("Triangulation")
{
}

CalculateConnectedComponentsWindow::~CalculateConnectedComponentsWindow() {}

std::string CalculateConnectedComponentsWindow::getType() const
{
    return "CalculateConnectedComponents";
}

std::string CalculateConnectedComponentsWindow::getDescription() const
{
    return "Window: CalculateConnectedComponents\n"
           "Title: Calculate Connected Components\n"
           "Purpose: Non-modal dialog for calculating connected components on a Triangulation asset and optionally splitting them into separate assets.\n\n"
           "Parameters:\n"
           "  - Target Asset: Triangulation asset to analyze\n"
           "  - Split into separate assets: Run SplitClustersToAssets after clustering finishes\n\n"
           "Dispatched Commands: CalculateConnectedComponents (async), SplitClustersToAssets (async, optional)";
}

void CalculateConnectedComponentsWindow::render()
{
    if (pendingFuture.valid() && pendingFuture.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
    {
        pendingFuture.get();
        if (hasGatedDatabase() && hasDefer() && !pendingComponentGuid.isEmpty())
        {
            GatedDatabase* db            = &getGatedDatabase();
            Windows*       win           = &getWindows();
            CADacomb::GUID targetGuid    = pendingAssetGuid;
            CADacomb::GUID componentGuid = pendingComponentGuid;
            getDefer().defer(
              [db, win, targetGuid, componentGuid]()
              {
                  size_t clusterCount = 0;
                  {
                      std::unique_ptr<ProjectReadView> view       = db->getReadView();
                      const auto*                      faceValues = view ? dynamic_cast<const FaceValuesResource*>(view->tryGetAsset(componentGuid)) : nullptr;
                      if (!faceValues)
                      {
                          return;
                      }
                      std::set<uint32_t> uniqueClusters(faceValues->getFaceValueIndices().begin(), faceValues->getFaceValueIndices().end());
                      clusterCount = uniqueClusters.size();
                  }
                  if (clusterCount == 0)
                  {
                      return;
                  }
                  std::vector<Polyglot::Node> resultGuids;
                  resultGuids.reserve(clusterCount);
                  for (size_t i = 0; i < clusterCount; i++)
                  {
                      resultGuids.push_back(Polyglot::Node(CADacomb::GUID::random().toString()));
                  }
                  Polyglot::Node splitCmd = {
                      {             "type",  "SplitClustersToAssets" },
                      {          "version",                        1 },
                      {        "assetGuid",    targetGuid.toString() },
                      {    "componentGuid", componentGuid.toString() },
                      { "resultAssetGuids",              resultGuids },
                      {     "deleteOrigin",                    false }
                  };
                  win->executeAsync(splitCmd);
              });
        }
        pendingAssetGuid     = CADacomb::GUID();
        pendingComponentGuid = CADacomb::GUID();
    }

    if (!isOpen() || !hasGatedDatabase())
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(420.0f, 175.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Calculate Connected Components"))
    {
        handleEscapeClose();

        (getReadView() ? assetComboBox.render(*getReadView()) : assetComboBox.render(getGatedDatabase()));

        ImGui::Checkbox("Split into separate assets", &splitIntoAssets);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool canCalculate = !assetComboBox.getSelectedGuid().isEmpty();
        ImGui::BeginDisabled(!canCalculate);
        if (ImGui::Button("Calculate", ImVec2(120.0f, 0.0f)))
        {
            executeCalculate();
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

void CalculateConnectedComponentsWindow::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
}

void CalculateConnectedComponentsWindow::executeCalculate()
{
    CADacomb::GUID selectedGuid = assetComboBox.getSelectedGuid();
    if (!hasGatedDatabase() || !hasDefer() || selectedGuid.isEmpty())
    {
        return;
    }

    Windows*       win           = &getWindows();
    bool           doSplit       = splitIntoAssets;
    CADacomb::GUID componentGuid = CADacomb::GUID::random();
    getDefer().defer(
      [this, win, selectedGuid, componentGuid, doSplit]()
      {
          Polyglot::Node command = {
              {            "type", "CalculateConnectedComponents" },
              {         "version",                              1 },
              { "resultAssetGuid",       componentGuid.toString() },
              {       "assetGuid",        selectedGuid.toString() },
              {            "name",         "Connected Components" }
          };
          std::future<void> future = win->executeAsync(command);
          if (doSplit)
          {
              pendingAssetGuid     = selectedGuid;
              pendingComponentGuid = componentGuid;
              pendingFuture        = std::move(future);
          }
      });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CalculateConnectedComponentsWindow/TypeAndOpenState")
{
    CalculateConnectedComponentsWindow window;
    CHECK(window.getType() == "CalculateConnectedComponents");
    CHECK(!window.isOpen());
    window.open();
    CHECK(window.isOpen());
    window.close();
    CHECK(!window.isOpen());
}
#endif
