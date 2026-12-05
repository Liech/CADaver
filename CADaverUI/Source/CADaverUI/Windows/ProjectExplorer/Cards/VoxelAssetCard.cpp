#include "Windows/ProjectExplorer/Cards/VoxelAssetCard.h"

#include "Windows/Conversion/SvoToStlConversionModal.h"
#include "Windows/Conversion/SvoToStlMarchingCubesConversionModal.h"
#include "Windows/Conversion/SvoToStlSurfaceNetsConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

VoxelAssetCard::VoxelAssetCard() {}

VoxelAssetCard::~VoxelAssetCard() {}

void VoxelAssetCard::renderContextMenuItems(GatedDatabase&, Windows* windows, const SceneGraphViewModel&, const SceneGraphNodeItem& node) const
{
    if (!windows)
    {
        return;
    }

    const CADacomb::GUID& assetGuid = node.getNode();

    if (ImGui::MenuItem("Save..."))
    {
        windows->open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows->get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("STL (Blocky)..."))
        {
            windows->open("SvoToStlConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlConversionModal>(windows->get("SvoToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("STL (SurfaceNets)..."))
        {
            windows->open("SvoToStlSurfaceNetsConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlSurfaceNetsConversionModal>(windows->get("SvoToStlSurfaceNetsConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("STL (Marching Cubes)..."))
        {
            windows->open("SvoToStlMarchingCubesConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlMarchingCubesConversionModal>(windows->get("SvoToStlMarchingCubesConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}
