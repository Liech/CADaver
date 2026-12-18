#include "Snapshot/Details/Resource/AnimationDetailsCollector.h"

#include "Database/Asset/Resource/AnimationResource.h"

AnimationDetailsCollector::AnimationDetailsCollector() {}

AnimationDetailsCollector::~AnimationDetailsCollector() {}

void AnimationDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& animResource = static_cast<const AnimationResource&>(asset);
    target["trackCount"]     = animResource.getClip().getTracks().size();
    target["duration"]       = animResource.getClip().getDuration();
    target["looping"]        = animResource.isLooping();
}
