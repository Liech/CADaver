#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional BoxRegion port accepting a single Link connection from a BoxRegionAsset.
class BoxRegionTargetPort final : public CADacomb::SceneGraph::Port
{
  public:
    BoxRegionTargetPort();
    virtual ~BoxRegionTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
