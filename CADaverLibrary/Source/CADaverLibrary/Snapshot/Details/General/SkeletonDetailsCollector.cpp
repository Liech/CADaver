#include "Snapshot/Details/General/SkeletonDetailsCollector.h"

#include "Database/Asset/SkeletonAsset.h"

SkeletonDetailsCollector::SkeletonDetailsCollector() {}

SkeletonDetailsCollector::~SkeletonDetailsCollector() {}

void SkeletonDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& skeletonAsset = static_cast<const SkeletonAsset&>(asset);
    target["boneCount"]       = skeletonAsset.getSkeleton().getJointCount();
}
