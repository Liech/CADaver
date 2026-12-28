#include "Core/Execution/AssetAccessRequest.h"

AssetAccessRequest::AssetAccessRequest() {}

AssetAccessRequest::AssetAccessRequest(const CADacomb::GUID& assetGuid, AssetAccessMode mode)
  : assetGuid(assetGuid)
  , mode(mode)
{
}

AssetAccessRequest::~AssetAccessRequest() {}

const CADacomb::GUID& AssetAccessRequest::getAssetGuid() const
{
    return assetGuid;
}

AssetAccessMode AssetAccessRequest::getMode() const
{
    return mode;
}
