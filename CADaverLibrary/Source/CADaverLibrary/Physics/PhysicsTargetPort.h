#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional Physics port accepting a single 1:1 Link connection from a physics resource.
class PhysicsTargetPort : public CADacomb::SceneGraph::Port
{
  public:
    PhysicsTargetPort();
    virtual ~PhysicsTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;

    bool getSupportsSoftBody() const;
    void setSupportsSoftBody(bool supports);

  private:
    bool supportsSoftBody = false;
};
