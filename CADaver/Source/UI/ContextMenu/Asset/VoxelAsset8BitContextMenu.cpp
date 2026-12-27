#include "UI/ContextMenu/Asset/VoxelAsset8BitContextMenu.h"

#include "Core/Execution/GatedDatabase.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

VoxelAsset8BitContextMenu::VoxelAsset8BitContextMenu() {}

VoxelAsset8BitContextMenu::~VoxelAsset8BitContextMenu() {}

void VoxelAsset8BitContextMenu::render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid)
{
    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("Voxel 1-Bit"))
        {
            gatedDatabase.executeAsync({
              {            "type",            "ConvertVoxel8BitTo1Bit" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                assetGuid.toString() },
              {    "deleteOrigin",                               false }
            });
        }
        ImGui::EndMenu();
    }
}
