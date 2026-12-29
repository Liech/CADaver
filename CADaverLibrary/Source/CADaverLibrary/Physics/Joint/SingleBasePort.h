#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional Base port limited to a single Attach or Link entry (used as a JointAsset's Child port).
class SingleBasePort final : public CADacomb::SceneGraph::Port
{
  public:
    SingleBasePort();
    virtual ~SingleBasePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    size_t                           getMaxConnections() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
