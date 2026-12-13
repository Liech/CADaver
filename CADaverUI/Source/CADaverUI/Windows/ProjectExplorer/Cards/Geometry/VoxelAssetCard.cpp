#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Conversion/Svo/SvoToStlConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlMarchingCubesConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlSurfaceNetsConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

VoxelAssetCard::VoxelAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

VoxelAssetCard::~VoxelAssetCard() {}

void VoxelAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    const CADacomb::GUID& assetGuid = getId();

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

    ImGui::Separator();
}

void VoxelAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string VoxelAssetCard::getIcon() const
{
    return "Voxel";
}

void VoxelAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {      "type",     "GetAssetInfo" },
                             {   "version",                  1 },
                             { "assetGuid", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetAssetInfo")
    {
        return;
    }

    uint32_t    dim      = res.value("dimension", static_cast<uint32_t>(0));
    std::string datatype = res.value("voxelDatatype", std::string());
    if (dim > 0)
    {
        if (!datatype.empty())
        {
            ImGui::TextDisabled("%u^3 (%s)", dim, datatype.c_str());
        }
        else
        {
            ImGui::TextDisabled("%u^3", dim);
        }
    }
}
