#include "Windows/IO/SaveAssetWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Component/SaveFileDialog.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"

#include <filesystem>
#include <imgui.h>
#include <vector>

SaveAssetWindow::SaveAssetWindow()
  : assetComboBox()
{
}

SaveAssetWindow::~SaveAssetWindow() {}

std::string SaveAssetWindow::getType() const
{
    return "SaveAsset";
}

std::string SaveAssetWindow::getDescription() const
{
    return "Window: SaveAsset\n"
           "Title: Save Asset\n"
           "Purpose: Dialog for exporting a CAD (STEP), mesh (STL), voxel (SVO), or image (PNG) asset from the project to disk.\n\n"
           "Parameters:\n"
           "  - Target Asset: Asset from the project to export\n"
           "  - Destination Path: Output file path on disk\n\n"
           "Dispatched Command: SaveAsset (async)";
}

void SaveAssetWindow::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        browseOnOpen = true;
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(480.0f, 180.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Save Asset"))
    {
        handleEscapeClose();

        (hasWindows() ? assetComboBox.render(getWindows().getProjectSnapshot()) : assetComboBox.render(getGatedDatabase()));

        if (browseOnOpen)
        {
            browseOnOpen = false;
            browseFile();
        }

        std::vector<char> pathBuf(512, 0);
        size_t            pathLen = filePath.size() < pathBuf.size() - 1 ? filePath.size() : pathBuf.size() - 1;
        std::copy(filePath.begin(), filePath.begin() + pathLen, pathBuf.begin());

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 90.0f);
        if (ImGui::InputText("##SaveAssetFilePath", pathBuf.data(), pathBuf.size()))
        {
            filePath = pathBuf.data();
        }
        ImGui::SameLine();
        if (ImGui::Button("Browse...", ImVec2(80.0f, 0.0f)))
        {
            browseFile();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool canSave = !assetComboBox.getSelectedGuid().isEmpty() && !filePath.empty();
        ImGui::BeginDisabled(!canSave);
        if (ImGui::Button("Save", ImVec2(120.0f, 0.0f)))
        {
            executeSave();
            close();
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

void SaveAssetWindow::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    assetComboBox.setSelectedGuid(assetGuid);
}

void SaveAssetWindow::browseFile()
{
    SaveFileDialog dialog;

    std::string defaultName = "model";
    std::string assetType   = "";
    if (hasGatedDatabase() && !assetComboBox.getSelectedGuid().isEmpty())
    {
        Polyglot::Node infoCmd = {
            {      "type",                             "GetAssetInfo" },
            {   "version",                                          1 },
            { "assetGuid", assetComboBox.getSelectedGuid().toString() }
        };
        Polyglot::Node infoRes = getGatedDatabase().execute(infoCmd);
        if (infoRes["type"].asString() == "GetAssetInfo")
        {
            defaultName = infoRes["assetName"].asString();
            assetType   = infoRes["assetType"].asString();
        }
    }

    if (assetType == "Cad")
    {
        dialog.addFilter("STEP File", { "step", "stp" });
        dialog.setSaveFileName(defaultName + ".step");
    }
    else if (assetType == "Triangulation")
    {
        dialog.addFilter("STL File", { "stl" });
        dialog.setSaveFileName(defaultName + ".stl");
    }
    else if (assetType == "Voxel1Bit")
    {
        dialog.addFilter("SVO Voxel File", { "cadacombsvo", "svo" });
        dialog.setSaveFileName(defaultName + ".cadacombsvo");
    }
    else if (assetType == "Voxel8Bit")
    {
        dialog.addFilter("MagicaVoxel File", { "vox" });
        dialog.addFilter("SVO Voxel File", { "cadacombsvo", "svo" });
        dialog.setSaveFileName(defaultName + ".vox");
    }
    else if (assetType == "Texture")
    {
        dialog.addFilter("PNG Image", { "png" });
        dialog.setSaveFileName(defaultName + ".png");
    }
    else if (assetType == "VectorGraphics")
    {
        dialog.addFilter("SVG Vector Graphics", { "svg" });
        dialog.setSaveFileName(defaultName + ".svg");
    }
    else if (assetType == "Sdf")
    {
        dialog.addFilter("SDF File", { "sdf" });
        dialog.setSaveFileName(defaultName + ".sdf");
    }
    else
    {
        dialog.addFilter("All Supported Assets", { "step", "stp", "stl", "cadacombsvo", "svo", "vox", "png", "svg", "sdf" });
        dialog.setSaveFileName(defaultName);
    }

    dialog.execute();
    if (!dialog.isCanceled())
    {
        filePath = dialog.getResultPath();
    }
}

void SaveAssetWindow::executeSave()
{
    CADacomb::GUID selectedGuid = assetComboBox.getSelectedGuid();
    if (!hasGatedDatabase() || !hasDefer() || selectedGuid.isEmpty() || filePath.empty())
    {
        return;
    }

    std::string savePath = filePath;
    if (std::filesystem::path(savePath).extension().empty())
    {
        Polyglot::Node infoCmd = {
            {      "type",          "GetAssetInfo" },
            {   "version",                       1 },
            { "assetGuid", selectedGuid.toString() }
        };
        Polyglot::Node infoRes = getGatedDatabase().execute(infoCmd);
        if (infoRes["type"].asString() == "GetAssetInfo")
        {
            savePath += getDefaultExtension(infoRes["assetType"].asString());
        }
    }

    GatedDatabase* db = &getGatedDatabase();
    getDefer().defer(
      [db, selectedGuid, savePath]()
      {
          Polyglot::Node command = {
              {        "type",             "SaveAsset" },
              {     "version",                       1 },
              {   "assetGuid", selectedGuid.toString() },
              { "destination",                savePath }
          };
          db->executeAsync(command);
      });
}

std::string SaveAssetWindow::getDefaultExtension(const std::string& assetType) const
{
    if (assetType == "Cad")
    {
        return ".step";
    }
    if (assetType == "Triangulation")
    {
        return ".stl";
    }
    if (assetType == "Voxel1Bit")
    {
        return ".cadacombsvo";
    }
    if (assetType == "Voxel8Bit")
    {
        return ".vox";
    }
    if (assetType == "Texture")
    {
        return ".png";
    }
    if (assetType == "Sdf")
    {
        return ".sdf";
    }
    return "";
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SaveAssetWindow/TypeAndDefaultState")
{
    SaveAssetWindow win;
    REQUIRE(win.getType() == "SaveAsset");
    REQUIRE(!win.isOpen());
    REQUIRE(!win.getDescription().empty());

    win.open();
    REQUIRE(win.isOpen());

    win.close();
    REQUIRE(!win.isOpen());
}
#endif
