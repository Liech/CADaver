#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional UV port accepting a single 1:1 Link connection from a UVResource.
class UVTargetPort final : public CADacomb::SceneGraph::Port
{
  public:
    UVTargetPort();
    virtual ~UVTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;

    size_t getCornerCount() const;
    void   setCornerCount(size_t count);

  private:
    size_t cornerCount = 0;
};
