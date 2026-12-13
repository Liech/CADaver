#pragma once

#include "UI/ContextMenu/AssetContextMenu.h"

// Context menu for 8-bit VoxelAsset8Bit viewport interactions.
class VoxelAsset8BitContextMenu : public AssetContextMenu
{
  public:
    VoxelAsset8BitContextMenu();
    virtual ~VoxelAsset8BitContextMenu();

    virtual void render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid) override;
};
