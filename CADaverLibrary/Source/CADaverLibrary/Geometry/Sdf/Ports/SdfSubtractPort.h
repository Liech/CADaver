#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female roadblock SDF port combining attached child SDF assets via CSG Subtract.
class SdfSubtractPort final : public CADacomb::SceneGraph::Port
{
  public:
    SdfSubtractPort();
    virtual ~SdfSubtractPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
