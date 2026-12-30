#pragma once

#include "UI/ContextMenu/AssetContextMenu.h"

// Context menu for 8-bit Voxel8BitResource viewport interactions.
class VoxelAsset8BitContextMenu final : public AssetContextMenu
{
  public:
    VoxelAsset8BitContextMenu();
    virtual ~VoxelAsset8BitContextMenu();

    virtual void render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid) override;
};
