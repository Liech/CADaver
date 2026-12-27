#include "Windows/Geometry/CalculateConnectedComponentsWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <chrono>
#include <imgui.h>
#include <nlohmann/json.hpp>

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
        Polyglot::Node result = pendingFuture.get();
        nlohmann::json json   = result.toJson();
        if (hasGatedDatabase() && hasDefer() && json.value("type", "") == "CalculateConnectedComponents" && json.contains("componentGuid"))
        {
            GatedDatabase* db            = &getGatedDatabase();
            CADacomb::GUID targetGuid    = pendingAssetGuid;
            std::string    componentGuid = json.at("componentGuid").get<std::string>();
            getDefer().defer(
              [db, targetGuid, componentGuid]()
              {
                  Polyglot::Node splitCmd = {
                      {          "type", "SplitClustersToAssets" },
                      {       "version",                       1 },
                      {     "assetGuid",   targetGuid.toString() },
                      { "componentGuid",           componentGuid },
                      {  "deleteOrigin",                   false }
                  };
                  db->executeAsync(splitCmd);
              });
        }
        pendingAssetGuid = CADacomb::GUID();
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

    GatedDatabase* db      = &getGatedDatabase();
    bool           doSplit = splitIntoAssets;
    getDefer().defer(
      [this, db, selectedGuid, doSplit]()
      {
          Polyglot::Node command = {
              {            "type",      "CalculateConnectedComponents" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",             selectedGuid.toString() },
              {            "name",              "Connected Components" }
          };
          std::future<Polyglot::Node> future = db->executeAsync(command);
          if (doSplit)
          {
              pendingAssetGuid = selectedGuid;
              pendingFuture    = std::move(future);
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
