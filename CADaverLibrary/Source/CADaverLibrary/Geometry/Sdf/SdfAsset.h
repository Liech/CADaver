#pragma once

#include "CADacomb/Math/Formula/Formula.h"
#include "CADacomb/Geometry/SDF/Sdf.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "Core/Database/Asset.h"

#include <string>
#include <unordered_set>

class Project;

// Headless data asset wrapping CADacomb::Sdf with optional linked Number and Gradient uniform ports.
class SdfAsset : public Asset
{
  public:
    SdfAsset();
    virtual ~SdfAsset();

    virtual std::string                                              getType() const override;
    std::string getDescription() const override;
    virtual std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> createPorts() const override;
    virtual size_t                                                   getSizeInBytes() const override;

    nlohmann::json toJson(CADacomb::ResourceStore& resourceStore) const override;
    void           fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore) override;

    const CADacomb::Sdf& getSdf() const;
    void                 setSdf(const CADacomb::Sdf& sdf);

    const CADacomb::Formula& getFormula() const;
    void                     setFormula(const CADacomb::Formula& formula);

    const CADacomb::AABB3& getAABB() const;
    void                   setAABB(const CADacomb::AABB3& aabb);

    virtual CADacomb::Sdf               resolveSdf(const Project& project, double currentTime) const;
    virtual CADacomb::AABB3             resolveCombinedAABB(const Project& project) const;
    bool                                isAttachedSdfChild(const Project& project) const;
    virtual std::vector<CADacomb::GUID> getLinkedInputAssetIds(const Project& project) const;

  protected:
    virtual CADacomb::Sdf resolveSdfInternal(const Project& project, double currentTime, std::unordered_set<std::string>& visited) const;

  private:
    CADacomb::AABB3 resolveCombinedAABBInternal(const Project& project, std::unordered_set<std::string>& visited) const;
    void            collectLinkedInputAssetIds(const Project& project, std::unordered_set<std::string>& visited, std::vector<CADacomb::GUID>& outIds) const;

    CADacomb::Sdf sdf;
};
