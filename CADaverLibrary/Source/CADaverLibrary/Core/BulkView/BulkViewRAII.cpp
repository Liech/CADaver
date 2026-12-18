#include "Core/BulkView/BulkViewRAII.h"

BulkViewRAII::BulkViewRAII(const CADacomb::GUID& assetGuidInput)
  : assetGuid(assetGuidInput)
{
    instanceCounter++;
}

BulkViewRAII::~BulkViewRAII()
{
    instanceCounter--;
}

const CADacomb::GUID& BulkViewRAII::getAssetGuid() const
{
    return assetGuid;
}

bool BulkViewRAII::isInUse()
{
    return instanceCounter.load() > 0;
}
