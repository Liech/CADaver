#include "Windows/IO/LoadAssetWindow.h"

#include "CADacomb/Core/Util/GUID.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/IO/FileReader.h"
#include "CADaverClient/Workspace/TaskRegistry.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Component/LoadFileDialog.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/IO/AssetLoaderFactory.h"
#include "Windows/Windows.h"

#include <cstdint>
#include <filesystem>
#include <imgui.h>
#include <memory>
#include <vector>

LoadAssetWindow::LoadAssetWindow() {}

LoadAssetWindow::~LoadAssetWindow() {}

std::string LoadAssetWindow::getType() const
{
    return "LoadAsset";
}

std::string LoadAssetWindow::getDescription() const
{
    return "Window: LoadAsset\n"
           "Title: Load Asset\n"
           "Purpose: Dialog for importing a CAD (STEP), mesh (STL, FBX), voxel (SVO), image (PNG), or vector graphics (SVG) asset file from disk into the project.\n\n"
           "Parameters:\n"
           "  - File Path: Path to the .step, .stp, .stl, .fbx, .cadacombsvo, .svo, .png, or .svg file on disk\n"
           "  - Asset Name: Name assigned to the loaded asset (defaults to file stem)\n\n"
           "Dispatched Command: LoadAsset (async)";
}

void LoadAssetWindow::render()
{
    if (!isOpen() || !hasGatedDatabase())
    {
        browseOnOpen = true;
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(480.0f, 180.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Load Asset"))
    {
        handleEscapeClose();

        if (browseOnOpen)
        {
            browseOnOpen = false;
            browseFile();
        }

        std::vector<char> pathBuf(512, 0);
        size_t            pathLen = filePath.size() < pathBuf.size() - 1 ? filePath.size() : pathBuf.size() - 1;
        std::copy(filePath.begin(), filePath.begin() + pathLen, pathBuf.begin());

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 90.0f);
        if (ImGui::InputText("##AssetFilePath", pathBuf.data(), pathBuf.size()))
        {
            filePath = pathBuf.data();
        }
        ImGui::SameLine();
        if (ImGui::Button("Browse...", ImVec2(80.0f, 0.0f)))
        {
            browseFile();
        }

        std::vector<char> nameBuf(256, 0);
        size_t            nameLen = assetName.size() < nameBuf.size() - 1 ? assetName.size() : nameBuf.size() - 1;
        std::copy(assetName.begin(), assetName.begin() + nameLen, nameBuf.begin());

        if (ImGui::InputText("Asset Name", nameBuf.data(), nameBuf.size()))
        {
            assetName = nameBuf.data();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool canLoad = !filePath.empty() && std::filesystem::exists(filePath);
        ImGui::BeginDisabled(!canLoad);
        if (ImGui::Button("Load", ImVec2(120.0f, 0.0f)))
        {
            executeLoad();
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

void LoadAssetWindow::browseFile()
{
    LoadFileDialog dialog;
    dialog.addFilter("All Supported Assets", { "step", "stp", "stl", "fbx", "cadacombsvo", "svo", "vox", "png", "jpg", "jpeg", "svg" });
    dialog.addFilter("STEP File", { "step", "stp" });
    dialog.addFilter("STL File", { "stl" });
    dialog.addFilter("FBX File", { "fbx" });
    dialog.addFilter("SVO Voxel File", { "cadacombsvo", "svo" });
    dialog.addFilter("MagicaVoxel File", { "vox" });
    dialog.addFilter("Image File", { "png", "jpg", "jpeg" });
    dialog.addFilter("SVG Vector Graphics", { "svg" });
    dialog.execute();

    if (!dialog.isCanceled())
    {
        filePath  = dialog.getResultPath();
        assetName = std::filesystem::path(filePath).stem().string();
    }
}

void LoadAssetWindow::executeLoad()
{
    if (!hasGatedDatabase() || filePath.empty())
    {
        return;
    }

    Workspace* ws = getWindows().getWorkspace();
    if (!ws)
    {
        return;
    }

    GatedDatabase*     db        = &getGatedDatabase();
    std::string        source    = filePath;
    std::string        fileName  = std::filesystem::path(filePath).filename().string();
    std::string        finalName = assetName.empty() ? std::filesystem::path(filePath).stem().string() : assetName;
    AssetLoaderFactory loaderFactory;
    std::string        assetType = loaderFactory.resolveAssetType("", Polyglot::Node(source), finalName);

    std::shared_ptr<std::vector<uint8_t>> loadedBytes = std::make_shared<std::vector<uint8_t>>();
    ws->getTaskRegistry().runAsync(
      "ReadFile",
      "Reading " + fileName,
      [source, loadedBytes]() { *loadedBytes = FileReader::readBytes(source); },
      [db, finalName, assetType, loadedBytes]()
      {
          if (loadedBytes->empty())
          {
              return;
          }
          Polyglot::Node command = {
              {      "type",                         "LoadAsset" },
              {   "version",                                   1 },
              { "assetGuid", CADacomb::GUID::random().toString() },
              {      "name",                           finalName },
              {    "source",                        *loadedBytes },
              { "assetType",                           assetType }
          };
          db->executeAsync(command);
      });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("LoadAssetWindow/TypeAndDefaultState")
{
    LoadAssetWindow win;
    REQUIRE(win.getType() == "LoadAsset");
    REQUIRE(!win.isOpen());
    REQUIRE(!win.getDescription().empty());

    win.open();
    REQUIRE(win.isOpen());

    win.close();
    REQUIRE(!win.isOpen());
}
#endif
