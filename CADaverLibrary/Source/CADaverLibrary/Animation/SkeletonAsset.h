#pragma once

#include "CADacomb/Simulation/Animation/Skeleton/Skeleton.h"
#include "Core/Database/Asset.h"

#include <string>

// Headless scene asset representing a skeletal joint hierarchy with Base, Skeleton, and Animation ports.
class SkeletonAsset final : public Asset
{
  public:
    SkeletonAsset();
    virtual ~SkeletonAsset();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    const CADacomb::Animation::Skeleton& getSkeleton() const;
    CADacomb::Animation::Skeleton&       getSkeleton();
    void                                 setSkeleton(const CADacomb::Animation::Skeleton& skeleton);

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

  private:
    void syncPortMetrics();

    CADacomb::Animation::Skeleton skeleton;
};
