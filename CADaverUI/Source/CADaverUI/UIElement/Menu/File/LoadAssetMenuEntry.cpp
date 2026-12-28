#include "UIElement/Menu/File/LoadAssetMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Component/LoadFileDialog.h"
#include "Core/Execution/GatedDatabase.h"

#include <filesystem>

LoadAssetMenuEntry::LoadAssetMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Load...", "File/Load", "", gatedDatabase, undoStack, windows)
{
}

LoadAssetMenuEntry::~LoadAssetMenuEntry() {}

std::string LoadAssetMenuEntry::getType() const
{
    return "LoadAsset";
}

std::string LoadAssetMenuEntry::getDescription() const
{
    return "Menu: File/Load\nImports a CAD (STEP), mesh (STL), or voxel (SVO) asset file into the project.";
}

void LoadAssetMenuEntry::click()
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

    if (dialog.isCanceled())
    {
        return;
    }

    std::string filePath = dialog.getResultPath();
    if (filePath.empty())
    {
        return;
    }

    std::string    assetName = std::filesystem::path(filePath).stem().string();
    Polyglot::Node command   = {
        {      "type",                         "LoadAsset" },
        {   "version",                                   1 },
        { "assetGuid", CADacomb::GUID::random().toString() },
        {      "name",                           assetName },
        {    "source",                            filePath },
        { "assetType",                                  "" }
    };
    gatedDatabase.executeAsync(command);
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("LoadAssetMenuEntry/TypeAndPath")
{
    GatedDatabase      db;
    UndoStack          us(db);
    Windows            windows;
    LoadAssetMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "LoadAsset");
    REQUIRE(entry.getLabel() == "Load...");
    REQUIRE(entry.getPath() == "File/Load");
    REQUIRE(entry.getShortcut().empty());
    REQUIRE(!entry.getDescription().empty());
}
#endif
