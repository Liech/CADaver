#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/Roadblock.h"

// Female roadblock SDF port combining attached child SDF assets via CSG Intersect.
class SdfIntersectPort final
  : public CADacomb::SceneGraph::Port
  , public CADacomb::SceneGraph::Roadblock
{
  public:
    SdfIntersectPort();
    virtual ~SdfIntersectPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
