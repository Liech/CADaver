#include "Rendering/Overlay/CadExtrudePreviewState.h"

CadExtrudePreviewState::CadExtrudePreviewState() {}

CadExtrudePreviewState::~CadExtrudePreviewState() {}

void CadExtrudePreviewState::setPreview(const CADacomb::GUID& newAssetGuid, const std::set<size_t>& newFaceIndices, double newDistance)
{
    bool targetChanged = !active || assetGuid != newAssetGuid || faceIndices != newFaceIndices;
    assetGuid          = newAssetGuid;
    faceIndices        = newFaceIndices;
    distance           = newDistance;
    active             = true;
    revision++;
    if (targetChanged)
    {
        targetRevision++;
        gizmoFrameReady = false;
    }
}

void CadExtrudePreviewState::setDistance(double newDistance)
{
    if (distance != newDistance)
    {
        distance = newDistance;
        revision++;
    }
}

void CadExtrudePreviewState::setGizmoFrame(const glm::dvec3& originWorld, const glm::dvec3& normalWorld)
{
    gizmoOriginWorld = originWorld;
    gizmoNormalWorld = normalWorld;
    gizmoFrameReady  = true;
}

void CadExtrudePreviewState::clear()
{
    if (!active)
    {
        return;
    }

    active          = false;
    gizmoFrameReady = false;
    assetGuid       = CADacomb::GUID();
    faceIndices.clear();
    distance = 0.0;
    revision++;
    targetRevision++;
}

bool CadExtrudePreviewState::isActive() const
{
    return active;
}

const CADacomb::GUID& CadExtrudePreviewState::getAssetGuid() const
{
    return assetGuid;
}

const std::set<size_t>& CadExtrudePreviewState::getFaceIndices() const
{
    return faceIndices;
}

double CadExtrudePreviewState::getDistance() const
{
    return distance;
}

size_t CadExtrudePreviewState::getRevision() const
{
    return revision;
}

size_t CadExtrudePreviewState::getTargetRevision() const
{
    return targetRevision;
}

bool CadExtrudePreviewState::hasGizmoFrame() const
{
    return gizmoFrameReady;
}

const glm::dvec3& CadExtrudePreviewState::getGizmoOriginWorld() const
{
    return gizmoOriginWorld;
}

const glm::dvec3& CadExtrudePreviewState::getGizmoNormalWorld() const
{
    return gizmoNormalWorld;
}
