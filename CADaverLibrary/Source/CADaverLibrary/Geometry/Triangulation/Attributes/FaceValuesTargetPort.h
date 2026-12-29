#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female zero-dimensional FaceValues port accepting a single 1:1 Link connection from a FaceValuesResource.
class FaceValuesTargetPort final : public CADacomb::SceneGraph::Port
{
  public:
    FaceValuesTargetPort();
    virtual ~FaceValuesTargetPort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;

    size_t getFaceCount() const;
    void   setFaceCount(size_t count);

  private:
    size_t faceCount = 0;
};
