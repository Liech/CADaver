#pragma once

#include "CADacomb/Geometry/CAD/Curve/SplineSampler.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"

// Female 2-dimensional Base port evaluating a twist-free transform along its SplineSampler from [progress, twistRadians].
class CurvePort : public CADacomb::SceneGraph::Port
{
  public:
    CurvePort();
    virtual ~CurvePort();

    std::string                      getClassName() const override;
    std::string                      getType() const override;
    size_t                           getDimensionCount() const override;
    CADacomb::SceneGraph::PortGender getGender() const override;
    size_t                           getMaxAttachments() const override;
    size_t                           getMaxLinks() const override;
    bool                             isRoadblock() const override;
    std::vector<double>              getDefaultParameters() const override;
    glm::dmat4                       portToMatrix(const std::vector<double>& parameters) const override;
    std::vector<double>              matrixToPort(const glm::dmat4& matrix) const override;

    nlohmann::json toJson() const override;
    void           fromJson(const nlohmann::json& json) override;

    const CADacomb::CAD::SplineSampler& getSampler() const;
    void                                setSampler(const CADacomb::CAD::SplineSampler& newSampler);

  private:
    CADacomb::CAD::SplineSampler sampler;
};
