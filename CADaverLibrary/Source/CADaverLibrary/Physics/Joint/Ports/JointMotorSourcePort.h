#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Link-only Male source port on JointMotorResource providing per-axis actuator config to joints.
class JointMotorSourcePort final : public CADacomb::SceneGraph::Port
{
  public:
    JointMotorSourcePort();
    virtual ~JointMotorSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
