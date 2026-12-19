#pragma once

#include "CADacomb/Simulation/Animation/KeyframeAnimation/AnimationClip.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless resource providing a reusable keyframe AnimationClip via AnimationSourcePort.
class AnimationResource : public Asset
{
  public:
    AnimationResource();
    virtual ~AnimationResource();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;

    const CADacomb::Animation::AnimationClip& getClip() const;
    CADacomb::Animation::AnimationClip&       getClip();
    void                                      setClip(const CADacomb::Animation::AnimationClip& clip);

    bool isLooping() const;
    void setLooping(bool looping);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    CADacomb::Animation::AnimationClip clip;
    bool                               looping = true;
};
