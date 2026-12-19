#pragma once

#include "CADacomb/Geometry/CAD/Curve/CurveSplitMode.h"
#include "CADacomb/Geometry/CAD/Curve/SplineSampler.h"
#include "Core/Database/Asset.h"

#include <cstddef>
#include <glm/glm.hpp>
#include <string>
#include <unordered_set>
#include <vector>

class GradientAsset;
class Project;

// Link-only asset that consumes one or more curves (and an optional spacing Gradient) and outputs split sub-curves.
class SplitCurveAsset : public Asset
{
  public:
    SplitCurveAsset();
    virtual ~SplitCurveAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;

    CADacomb::CAD::CurveSplitMode getSplitMode() const;
    void                          setSplitMode(CADacomb::CAD::CurveSplitMode newMode);

    size_t getCount() const;
    void   setCount(size_t newCount);

    double getDistance() const;
    void   setDistance(double newDistance);

    std::vector<CADacomb::CAD::SplineSampler> evaluateCurves(const Project& project) const;
    std::shared_ptr<const Asset>              findLinkedCurveSource(const Project& project) const;
    std::shared_ptr<const GradientAsset>      findLinkedGradient(const Project& project) const;
    glm::dmat4                                resolveSourceWorldTransform(const Project& project) const;
    size_t                                    computeInputSignature(const Project& project) const;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

    static std::string                   modeToString(CADacomb::CAD::CurveSplitMode mode);
    static CADacomb::CAD::CurveSplitMode modeFromString(const std::string& modeString);

  private:
    std::vector<CADacomb::CAD::SplineSampler> evaluateCurvesInternal(const Project& project, std::unordered_set<std::string>& visited) const;
    glm::dmat4                                resolveSourceWorldTransformInternal(const Project& project, std::unordered_set<std::string>& visited) const;
    size_t                                    computeInputSignatureInternal(const Project& project, std::unordered_set<std::string>& visited) const;

    CADacomb::CAD::CurveSplitMode splitMode = CADacomb::CAD::CurveSplitMode::FixedCount;
    size_t                        count     = 8;
    double                        distance  = 1.0;
};
