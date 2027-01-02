#pragma once

#include "Geometry/Triangulation/TriangulationRayPicker.h"
#include "Workspace/Selection/Picking/AssetRayPicker.h"

#include <glm/glm.hpp>

class CadAsset;

// Ray and frustum picker for CadAsset selecting B-Rep vertices, edges, and faces.
class CadAssetRayPicker final : public AssetRayPicker
{
  public:
    CadAssetRayPicker();
    virtual ~CadAssetRayPicker();

    virtual void                                setPickPixelScale(double worldUnitsPerPixelAtOrigin, double worldUnitsPerPixelPerDistance) override;
    virtual CADacomb::AABB3                     getAABB(const Asset& asset) const override;
    virtual PickResult                          pick(const CADacomb::Ray& ray, const Asset& asset) const override;
    virtual bool                                supportsSubObjectFrustumPicking() const override;
    virtual std::shared_ptr<SubObjectSelection> pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const override;
    virtual void rasterizeForVisibility(const SelectionFrustum& localFrustum, const Asset& asset, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const override;
    virtual std::shared_ptr<SubObjectSelection> buildVisibleSelection(const SelectionFrustum&  localFrustum,
                                                                      const Asset&             asset,
                                                                      RectSelectionContainment containment,
                                                                      const std::set<size_t>&  visibleSubObjects) const override;

  private:
    double computeTolerance(double rayT, double pixelRadius) const;
    bool   isOccludedBySurface(const CADacomb::Ray& ray, const glm::dvec3& targetPoint, const CadAsset& cadAsset, double occlusionEps) const;

    TriangulationRayPicker triangulationPicker;
    double                 pickPixelSizeAtOrigin = 0.0;
    double                 pickPixelSizeSlope    = 0.0;
};
