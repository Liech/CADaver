#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional ColorTable port accepting a single Link connection from a ColorTableResource.
class ColorTableTargetPort final : public CADacomb::SceneGraph::Port
{
  public:
    ColorTableTargetPort();
    virtual ~ColorTableTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
