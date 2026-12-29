#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <glm/glm.hpp>
#include <set>

// Shared live-preview state between CadExtrudeGizmoController (UI) and CadExtrudePreviewRenderer (3D rendering).
class CadExtrudePreviewState final
{
  public:
    CadExtrudePreviewState();
    virtual ~CadExtrudePreviewState();

    void setPreview(const CADacomb::GUID& assetGuid, const std::set<size_t>& faceIndices, double distance);
    void setDistance(double distance);
    void setGizmoFrame(const glm::dvec3& originWorld, const glm::dvec3& normalWorld);
    void clear();

    bool                    isActive() const;
    const CADacomb::GUID&   getAssetGuid() const;
    const std::set<size_t>& getFaceIndices() const;
    double                  getDistance() const;
    size_t                  getRevision() const;
    size_t                  getTargetRevision() const;

    bool              hasGizmoFrame() const;
    const glm::dvec3& getGizmoOriginWorld() const;
    const glm::dvec3& getGizmoNormalWorld() const;

  private:
    CADacomb::GUID   assetGuid;
    std::set<size_t> faceIndices;
    glm::dvec3       gizmoOriginWorld = glm::dvec3(0.0);
    glm::dvec3       gizmoNormalWorld = glm::dvec3(0.0, 0.0, 1.0);
    double           distance         = 0.0;
    size_t           revision         = 0;
    size_t           targetRevision   = 0;
    bool             active           = false;
    bool             gizmoFrameReady  = false;
};
