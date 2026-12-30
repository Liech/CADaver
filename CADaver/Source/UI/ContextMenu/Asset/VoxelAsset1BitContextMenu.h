#pragma once

#include "UI/ContextMenu/AssetContextMenu.h"

// Context menu for 1-bit Voxel1BitResource viewport interactions.
class VoxelAsset1BitContextMenu final : public AssetContextMenu
{
  public:
    VoxelAsset1BitContextMenu();
    virtual ~VoxelAsset1BitContextMenu();

    virtual void render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid) override;
};
