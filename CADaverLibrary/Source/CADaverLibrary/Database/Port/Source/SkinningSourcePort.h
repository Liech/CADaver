#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Male zero-dimensional Skinning port providing a 1:1 Link connection from a TriangulationSkinningResource.
class SkinningSourcePort : public CADacomb::SceneGraph::Port
{
  public:
    SkinningSourcePort();
    virtual ~SkinningSourcePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
};
