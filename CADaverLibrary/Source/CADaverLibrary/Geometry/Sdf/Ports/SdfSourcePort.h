#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Male zero-dimensional SDF port mounting this SdfResource as a CSG child of another SdfResource via Attach connections.
class SdfSourcePort final : public CADacomb::SceneGraph::Port
{
  public:
    SdfSourcePort();
    virtual ~SdfSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
