#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAsset8BitCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

VoxelAsset8BitCard::VoxelAsset8BitCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

VoxelAsset8BitCard::~VoxelAsset8BitCard() {}

void VoxelAsset8BitCard::renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const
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
        if (ImGui::MenuItem("Voxel 1-Bit"))
        {
            gatedDatabase.executeAsync({
              {         "type", "ConvertVoxel8BitTo1Bit" },
              {      "version",                        1 },
              {    "assetGuid",     assetGuid.toString() },
              { "deleteOrigin",                    false }
            });
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void VoxelAsset8BitCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string VoxelAsset8BitCard::getIcon() const
{
    return "Voxel8Bit";
}

void VoxelAsset8BitCard::renderCustomBody()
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

    uint32_t dim = res.value("dimension", static_cast<uint32_t>(0));
    if (dim > 0)
    {
        ImGui::TextDisabled("%u^3 (8-Bit)", dim);
    }
}
