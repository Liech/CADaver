#pragma once

#include "CADacomb/Geometry/SDF/Sdf.h"
#include "Core/Database/Asset.h"

#include <glm/glm.hpp>
#include <string>
#include <unordered_set>
#include <vector>

namespace CADacomb
{
    class Formula;
}

class Project;

// Link-only resource wrapping CADacomb::Sdf with CSG attach ports and optional linked Number and Gradient uniform ports.
class SdfResource final : public Asset
{
  public:
    SdfResource();
    virtual ~SdfResource();

    virtual std::string getType() const override;
    std::string         getDescription() const override;
    virtual size_t      getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;
    Polyglot::Node toAPI() const override;

    const CADacomb::Sdf& getSdf() const;
    void                 setSdf(const CADacomb::Sdf& sdf);

    const CADacomb::Formula& getFormula() const;
    void                     setFormula(const CADacomb::Formula& formula);

    double getSmoothness() const;
    void   setSmoothness(double smoothness);

    CADacomb::Sdf               resolveSdf(const Project& project, double currentTime, const CADacomb::GUID& regionId = CADacomb::GUID()) const;
    CADacomb::Sdf               resolveSdfInContext(const Project& project, double currentTime, const glm::dmat4& contextTransform, std::unordered_set<std::string>& visited) const;
    std::vector<CADacomb::GUID> getLinkedInputAssetIds(const Project& project) const;

  private:
    void collectLinkedInputAssetIds(const Project& project, std::unordered_set<std::string>& visited, std::vector<CADacomb::GUID>& outIds) const;

    CADacomb::Sdf sdf;
};
