#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAsset1BitCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Conversion/Svo/SvoToStlConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlMarchingCubesConversionModal.h"
#include "Windows/Conversion/Svo/SvoToStlSurfaceNetsConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

VoxelAsset1BitCard::VoxelAsset1BitCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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

    ImGui::Separator();
}

void VoxelAsset1BitCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string VoxelAsset1BitCard::getIcon() const
{
    return "Voxel1Bit";
}

void VoxelAsset1BitCard::renderCustomBody()
{
    std::optional<AssetSnapshot> assetSnap = getSnapshot().findAsset(getId());
    if (!assetSnap.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data = details.getData();
    uint32_t              dim  = data.contains("dimension") ? static_cast<uint32_t>(data["dimension"].asSize()) : 0u;
    if (dim > 0)
    {
        ImGui::TextDisabled("%u^3 (1-Bit)", dim);
    }
}
