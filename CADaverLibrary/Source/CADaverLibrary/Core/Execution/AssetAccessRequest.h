#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/AssetAccessMode.h"

// Associates a required asset GUID with the lock/access mode needed by a command.
class AssetAccessRequest final
{
  public:
    AssetAccessRequest();
    AssetAccessRequest(const CADacomb::GUID& assetGuid, AssetAccessMode mode);
    virtual ~AssetAccessRequest();

    const CADacomb::GUID& getAssetGuid() const;
    AssetAccessMode       getMode() const;

  private:
    CADacomb::GUID  assetGuid;
    AssetAccessMode mode = AssetAccessMode::SharedRead;
};
