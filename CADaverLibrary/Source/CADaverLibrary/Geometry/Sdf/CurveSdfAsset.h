#pragma once

#include "Geometry/Sdf/SdfAsset.h"

#include <cstddef>
#include <string>
#include <unordered_set>
#include <vector>

// Formula-driven SdfAsset evaluated in the local frame of one or more linked curves (CurveAsset or SplitCurveAsset).
class CurveSdfAsset : public SdfAsset
{
  public:
    CurveSdfAsset();
    virtual ~CurveSdfAsset();

    std::string                                              getType() const override;
    std::string getDescription() const override;
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    size_t                                                   getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

    size_t getSamplesPerCurve() const;
    void   setSamplesPerCurve(size_t count);

    double getSmoothBlend() const;
    void   setSmoothBlend(double blend);

    double getPadding() const;
    void   setPadding(double value);

    CADacomb::Sdf               resolveSdf(const Project& project, double currentTime) const override;
    CADacomb::AABB3             resolveCombinedAABB(const Project& project) const override;
    std::vector<CADacomb::GUID> getLinkedInputAssetIds(const Project& project) const override;

    size_t countLinkedCurves(const Project& project) const;

  protected:
    CADacomb::Sdf resolveSdfInternal(const Project& project, double currentTime, std::unordered_set<std::string>& visited) const override;

  private:
    size_t samplesPerCurve = 8;
    double smoothBlend     = 0.0;
    double padding         = 0.5;
};
