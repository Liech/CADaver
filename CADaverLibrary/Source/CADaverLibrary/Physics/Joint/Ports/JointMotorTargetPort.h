#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Link-only Female target port on JointAsset accepting JointMotorResource links.
class JointMotorTargetPort final : public CADacomb::SceneGraph::Port
{
  public:
    JointMotorTargetPort();
    virtual ~JointMotorTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
