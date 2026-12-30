#include "Windows/SaveAssetWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Component/SaveFileDialog.h"
#include "Core/Database/Asset.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Core/IO/AssetExporter.h"
#include "Windows/App/TaskNotificationModal.h"
#include "Windows/Windows.h"

#include <filesystem>
#include <imgui.h>
#include <memory>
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

        (getReadView() ? assetComboBox.render(*getReadView()) : assetComboBox.render(getGatedDatabase()));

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
    contextRegionGuid = CADacomb::GUID();
}

void SaveAssetWindow::setContextRegion(const CADacomb::GUID& newContextRegionGuid)
{
    contextRegionGuid = newContextRegionGuid;
}

void SaveAssetWindow::browseFile()
{
    SaveFileDialog dialog;

    std::string defaultName = "model";
    std::string assetType   = "";
    if (hasGatedDatabase() && !assetComboBox.getSelectedGuid().isEmpty())
    {
        std::unique_ptr<ProjectReadView> ownedView;
        const ProjectReadView*           view = getReadView();
        if (!view)
        {
            ownedView = getGatedDatabase().getReadView();
            view      = ownedView.get();
        }
        if (const Asset* asset = view ? view->tryGetAsset(assetComboBox.getSelectedGuid()) : nullptr)
        {
            defaultName = asset->getName();
            assetType   = asset->getType();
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
        std::unique_ptr<ProjectReadView> ownedView;
        const ProjectReadView*           view = getReadView();
        if (!view)
        {
            ownedView = getGatedDatabase().getReadView();
            view      = ownedView.get();
        }
        if (const Asset* asset = view ? view->tryGetAsset(selectedGuid) : nullptr)
        {
            savePath += getDefaultExtension(asset->getType());
        }
    }

    GatedDatabase* db       = &getGatedDatabase();
    Windows*       win      = &getWindows();
    CADacomb::GUID regionId = contextRegionGuid;
    getDefer().defer(
      [db, win, selectedGuid, regionId, savePath]()
      {
          std::unique_ptr<ProjectReadView> view = db->getReadView();
          std::string                      error;
          if (!AssetExporter::save(view->getProject(), view->getCurrentTime(), selectedGuid, regionId, Polyglot::Node(savePath), error))
          {
              win->open("TaskNotification");
              if (std::shared_ptr<TaskNotificationModal> modal = std::dynamic_pointer_cast<TaskNotificationModal>(win->get("TaskNotification")))
              {
                  modal->setMessage("Operation 'SaveAsset' failed: " + error);
              }
          }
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
    if (assetType == "VectorGraphics")
    {
        return ".svg";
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
