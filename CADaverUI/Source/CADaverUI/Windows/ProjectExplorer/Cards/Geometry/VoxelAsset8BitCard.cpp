#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAsset8BitCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

VoxelAsset8BitCard::VoxelAsset8BitCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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
        ImGui::TextDisabled("%u^3 (8-Bit)", dim);
    }
}
