#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional Skinning port accepting a single 1:1 Link connection from a TriangulationSkinningResource.
class SkinningTargetPort final : public CADacomb::SceneGraph::Port
{
  public:
    SkinningTargetPort();
    virtual ~SkinningTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;

    size_t getVertexCount() const;
    void   setVertexCount(size_t count);

  private:
    size_t vertexCount = 0;
};
