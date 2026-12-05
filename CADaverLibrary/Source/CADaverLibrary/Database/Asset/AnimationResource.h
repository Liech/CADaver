#pragma once

#include "CADacomb/Animation/KeyframeAnimation/AnimationClip.h"
#include "Database/Asset.h"

#include <string>

// Headless resource providing a reusable keyframe AnimationClip via AnimationSourcePort.
class AnimationResource : public Asset
{
  public:
    AnimationResource();
    virtual ~AnimationResource();

    std::string                                              getType() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;

    const CADacomb::Animation::AnimationClip& getClip() const;
    CADacomb::Animation::AnimationClip&       getClip();
    void                                      setClip(const CADacomb::Animation::AnimationClip& clip);

    bool isLooping() const;
    void setLooping(bool looping);

    nlohmann::json toJson(CADacomb::Scene::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore) override;

  private:
    CADacomb::Animation::AnimationClip clip;
    bool                               looping = true;
};
