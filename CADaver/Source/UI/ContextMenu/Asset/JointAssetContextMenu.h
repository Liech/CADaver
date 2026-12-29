#pragma once

#include "UI/ContextMenu/AssetContextMenu.h"

// Context menu for JointAsset in the 3D viewport and asset menus.
class JointAssetContextMenu final : public AssetContextMenu
{
  public:
    JointAssetContextMenu();
    virtual ~JointAssetContextMenu();

    void render(GatedDatabase& gatedDatabase, Windows& windows, const CADacomb::GUID& assetGuid) override;
};
