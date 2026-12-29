#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional Skeleton port accepting a single Link connection from a SkeletonAsset.
class SkeletonTargetPort final : public CADacomb::SceneGraph::Port
{
  public:
    SkeletonTargetPort();
    virtual ~SkeletonTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
    bool                             isCompatibleWith(const CADacomb::SceneGraph::Port& other) const override;

    size_t getRequiredJointCount() const;
    void   setRequiredJointCount(size_t count);

  private:
    size_t requiredJointCount = 0;
};
