#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Male zero-dimensional Skeleton port providing unlimited Link connections from a SkeletonAsset.
class SkeletonSourcePort final : public CADacomb::SceneGraph::Port
{
  public:
    SkeletonSourcePort();
    virtual ~SkeletonSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;

    size_t getJointCount() const;
    void   setJointCount(size_t count);

  private:
    size_t jointCount = 0;
};
