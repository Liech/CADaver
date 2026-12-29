#pragma once

#include "CADacomb/Geometry/SDF/Sdf.h"
#include "Core/Database/Asset.h"

#include <cstddef>
#include <string>
#include <unordered_set>
#include <vector>

namespace CADacomb
{
    class AABB3;
    class Formula;
}

class Project;

// Formula-driven SDF asset evaluated in the local frame of one or more linked curves (CurveAsset or SplitCurveAsset).
class CurveSdfAsset final : public Asset
{
  public:
    CurveSdfAsset();
    virtual ~CurveSdfAsset();

    std::string getType() const override;
    std::string getDescription() const override;
    size_t      getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

    const CADacomb::Sdf& getSdf() const;
    void                 setSdf(const CADacomb::Sdf& sdf);

    const CADacomb::Formula& getFormula() const;
    void                     setFormula(const CADacomb::Formula& formula);

    const CADacomb::AABB3& getAABB() const;
    void                   setAABB(const CADacomb::AABB3& aabb);

    size_t getSamplesPerCurve() const;
    void   setSamplesPerCurve(size_t count);

    double getSmoothBlend() const;
    void   setSmoothBlend(double blend);

    double getPadding() const;
    void   setPadding(double value);

    double getSmoothness() const;
    void   setSmoothness(double smoothness);

    CADacomb::Sdf               resolveSdf(const Project& project, double currentTime) const;
    CADacomb::AABB3             resolveCombinedAABB(const Project& project) const;
    std::vector<CADacomb::GUID> getLinkedInputAssetIds(const Project& project) const;

    size_t countLinkedCurves(const Project& project) const;

  private:
    CADacomb::Sdf   resolveSdfInternal(const Project& project, double currentTime, std::unordered_set<std::string>& visited) const;
    CADacomb::AABB3 resolveCombinedAABBInternal(const Project& project, std::unordered_set<std::string>& visited) const;
    void            collectLinkedInputAssetIds(const Project& project, std::unordered_set<std::string>& visited, std::vector<CADacomb::GUID>& outIds) const;

    CADacomb::Sdf sdf;
    size_t        samplesPerCurve = 8;
    double        smoothBlend     = 0.0;
    double        padding         = 0.5;
};
