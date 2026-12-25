#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Male zero-dimensional Physics port providing a 1:1 Link connection from a physics resource.
class PhysicsSourcePort : public CADacomb::SceneGraph::Port
{
  public:
    PhysicsSourcePort();
    virtual ~PhysicsSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
    bool                             isCompatibleWith(const CADacomb::SceneGraph::Port& other) const override;

    bool getRequiresSoftBodySupport() const;
    void setRequiresSoftBodySupport(bool requiresSupport);

  private:
    bool requiresSoftBodySupport = false;
};
