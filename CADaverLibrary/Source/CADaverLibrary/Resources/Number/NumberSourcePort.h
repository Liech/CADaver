#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional Number port providing a scalar value via Link connections.
class NumberSourcePort final : public CADacomb::SceneGraph::Port
{
  public:
    NumberSourcePort();
    virtual ~NumberSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
