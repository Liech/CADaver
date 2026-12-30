#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAsset1BitCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Windows/Conversion/Svo/SvoToStlConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlMarchingCubesConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlSurfaceNetsConversionModal.h"
#include "Windows/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

VoxelAsset1BitCard::VoxelAsset1BitCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

VoxelAsset1BitCard::~VoxelAsset1BitCard() {}

void VoxelAsset1BitCard::renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const
{
    const CADacomb::GUID& assetGuid = getId();

    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
            window->setContextRegion(getContextRegion());
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("Voxel 8-Bit"))
        {
            windows.executeAsync({
              {            "type",            "ConvertVoxel1BitTo8Bit" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                assetGuid.toString() },
              {       "fillIndex",                                   1 },
              {    "deleteOrigin",                               false }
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
                modal->setContextRegion(getContextRegion());
            }
        }
        if (ImGui::MenuItem("STL (SurfaceNets)..."))
        {
            windows.open("SvoToStlSurfaceNetsConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlSurfaceNetsConversionModal>(windows.get("SvoToStlSurfaceNetsConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
                modal->setContextRegion(getContextRegion());
            }
        }
        if (ImGui::MenuItem("STL (Marching Cubes)..."))
        {
            windows.open("SvoToStlMarchingCubesConversion");
            auto modal = std::dynamic_pointer_cast<SvoToStlMarchingCubesConversionModal>(windows.get("SvoToStlMarchingCubesConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
                modal->setContextRegion(getContextRegion());
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void VoxelAsset1BitCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string VoxelAsset1BitCard::getIcon() const
{
    return "Voxel1Bit";
}

void VoxelAsset1BitCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* voxel = dynamic_cast<const Voxel1BitResource*>(readView.tryGetAsset(getId()));
    if (!voxel)
    {
        return;
    }

    uint32_t dim = voxel->getDimension();
    if (dim > 0)
    {
        ImGui::TextDisabled("%u^3 (1-Bit)", dim);
    }
}
