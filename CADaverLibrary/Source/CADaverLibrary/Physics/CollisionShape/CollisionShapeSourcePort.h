#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Male zero-dimensional CollisionShape port providing 1:N Link connections from a CollisionShapeResource.
class CollisionShapeSourcePort final : public CADacomb::SceneGraph::Port
{
  public:
    CollisionShapeSourcePort();
    virtual ~CollisionShapeSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
