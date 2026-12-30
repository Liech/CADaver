#include "Workspace/Selection/Picking/PickResult.h"

#include "Workspace/Selection/SubObjectSelection.h"

#include <utility>

PickResult::PickResult() {}

PickResult::~PickResult() {}

bool PickResult::isHit() const
{
    return hit;
}

const CADacomb::GUID& PickResult::getAssetGuid() const
{
    return assetGuid;
}

const CADacomb::GUID& PickResult::getContextRegionGuid() const
{
    return contextRegionGuid;
}

bool PickResult::hasContextRegion() const
{
    return !contextRegionGuid.isEmpty();
}

const std::string& PickResult::getAssetType() const
{
    return assetType;
}

double PickResult::getDistance() const
{
    return distance;
}

const glm::dvec3& PickResult::getHitPoint() const
{
    return hitPoint;
}

bool PickResult::hasSubObject() const
{
    return subObject != nullptr;
}

std::shared_ptr<const SubObjectSelection> PickResult::getSubObject() const
{
    return subObject;
}

void PickResult::setHit(const CADacomb::GUID& guid, const std::string& type, double dist, const glm::dvec3& point)
{
    hit       = true;
    assetGuid = guid;
    assetType = type;
    distance  = dist;
    hitPoint  = point;
}

void PickResult::setContextRegionGuid(const CADacomb::GUID& guid)
{
    contextRegionGuid = guid;
}

void PickResult::setSubObject(std::shared_ptr<SubObjectSelection> selection)
{
    subObject = std::move(selection);
}
