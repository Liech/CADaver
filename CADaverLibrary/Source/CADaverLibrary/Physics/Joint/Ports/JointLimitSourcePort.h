#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Link-only Male source port on JointLimitResource providing per-axis hard/soft limit data to joints.
class JointLimitSourcePort final : public CADacomb::SceneGraph::Port
{
  public:
    JointLimitSourcePort();
    virtual ~JointLimitSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
