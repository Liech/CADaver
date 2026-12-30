#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

class SubObjectSelection;

// Result of a 3D viewport pick query against project assets.
class PickResult final
{
  public:
    PickResult();
    virtual ~PickResult();

    bool                                      isHit() const;
    const CADacomb::GUID&                     getAssetGuid() const;
    const CADacomb::GUID&                     getContextRegionGuid() const;
    bool                                      hasContextRegion() const;
    const std::string&                        getAssetType() const;
    double                                    getDistance() const;
    const glm::dvec3&                         getHitPoint() const;
    bool                                      hasSubObject() const;
    std::shared_ptr<const SubObjectSelection> getSubObject() const;

    void setHit(const CADacomb::GUID& guid, const std::string& type, double dist, const glm::dvec3& point);
    void setContextRegionGuid(const CADacomb::GUID& guid);
    void setSubObject(std::shared_ptr<SubObjectSelection> selection);

  private:
    bool                                hit = false;
    CADacomb::GUID                      assetGuid;
    CADacomb::GUID                      contextRegionGuid;
    std::string                         assetType;
    double                              distance = 0.0;
    glm::dvec3                          hitPoint = glm::dvec3(0.0);
    std::shared_ptr<SubObjectSelection> subObject;
};
