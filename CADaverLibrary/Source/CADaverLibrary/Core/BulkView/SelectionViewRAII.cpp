#include "Core/BulkView/SelectionViewRAII.h"

SelectionViewRAII::SelectionViewRAII(const CADacomb::GUID& assetGuidInput)
  : assetGuid(assetGuidInput)
{
    instanceCounter++;
}

SelectionViewRAII::~SelectionViewRAII()
{
    instanceCounter--;
}

const CADacomb::GUID& SelectionViewRAII::getAssetGuid() const
{
    return assetGuid;
}

bool SelectionViewRAII::isInUse()
{
    return instanceCounter.load() > 0;
}
