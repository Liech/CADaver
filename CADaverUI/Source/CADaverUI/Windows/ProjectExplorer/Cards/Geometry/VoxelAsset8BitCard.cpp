#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAsset8BitCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Windows/SaveAssetWindow.h"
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
            window->setContextRegion(getContextRegion());
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("Voxel 1-Bit"))
        {
            windows.executeAsync({
              {            "type",            "ConvertVoxel8BitTo1Bit" },
              {         "version",                                   1 },
              { "resultAssetGuid", CADacomb::GUID::random().toString() },
              {       "assetGuid",                assetGuid.toString() },
              {    "deleteOrigin",                               false }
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

void VoxelAsset8BitCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* voxel = dynamic_cast<const Voxel8BitResource*>(readView.tryGetAsset(getId()));
    if (!voxel)
    {
        return;
    }

    uint32_t dim = voxel->getDimension();
    if (dim > 0)
    {
        ImGui::TextDisabled("%u^3 (8-Bit)", dim);
    }
}
