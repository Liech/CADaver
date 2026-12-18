#include "UI/ContextMenu/Asset/VoxelAsset1BitContextMenu.h"

#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Conversion/Svo/SvoToStlConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlMarchingCubesConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlSurfaceNetsConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

VoxelAsset1BitContextMenu::VoxelAsset1BitContextMenu() {}

VoxelAsset1BitContextMenu::~VoxelAsset1BitContextMenu() {}

void VoxelAsset1BitContextMenu::render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid)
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
        if (ImGui::MenuItem("Voxel 8-Bit"))
        {
            gatedDatabase.executeAsync({
              {         "type", "ConvertVoxel1BitTo8Bit" },
              {      "version",                        1 },
              {    "assetGuid",     assetGuid.toString() },
              { "deleteOrigin",                    false }
            });
        }
        ImGui::Separator();
        if (ImGui::MenuItem("STL (Blocky)..."))
        {
            windows.open("SvoToStlConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlConversionModal>(windows.get("SvoToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("STL (SurfaceNets)..."))
        {
            windows.open("SvoToStlSurfaceNetsConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlSurfaceNetsConversionModal>(windows.get("SvoToStlSurfaceNetsConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("STL (Marching Cubes)..."))
        {
            windows.open("SvoToStlMarchingCubesConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlMarchingCubesConversionModal>(windows.get("SvoToStlMarchingCubesConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    if (ImGui::MenuItem("Add RigidBody..."))
    {
        nlohmann::json result = gatedDatabase
                                  .execute({
                                    {     "type",    "CreateRigidBody" },
                                    {  "version",                    1 },
                                    {     "name",          "RigidBody" },
                                    { "isStatic",                false },
                                    {   "target", assetGuid.toString() }
        })
                                  .toJson();
        if (result.at("type").get<std::string>() == "CreateRigidBody")
        {
            windows.open("RigidBodyEdit");
            auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
            if (editWindow)
            {
                editWindow->setTarget(CADacomb::GUID(result.at("asset").get<std::string>()));
            }
        }
    }
}
