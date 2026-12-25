#include "Geometry/Triangulation/TriangulationAssetRayPicker.h"

#include "Geometry/Triangulation/TriangulationAsset.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "Workspace/Selection/Picking/PickResult.h"

TriangulationAssetRayPicker::TriangulationAssetRayPicker() {}

TriangulationAssetRayPicker::~TriangulationAssetRayPicker() {}

CADacomb::AABB3 TriangulationAssetRayPicker::getAABB(const Asset& asset) const
{
    const auto& triAsset = static_cast<const TriangulationAsset&>(asset);
    return triangulationPicker.getAABB(triAsset.getTriangulation());
}

PickResult TriangulationAssetRayPicker::pick(const CADacomb::Ray& ray, const Asset& asset) const
{
    const auto& triAsset = static_cast<const TriangulationAsset&>(asset);
    return triangulationPicker.pick(ray, triAsset.getTriangulation(), triAsset.getId(), triAsset.getType());
}

bool TriangulationAssetRayPicker::supportsSubObjectFrustumPicking() const
{
    return true;
}

std::shared_ptr<SubObjectSelection> TriangulationAssetRayPicker::pickFrustum(const SelectionFrustum& localFrustum, const Asset& asset, RectSelectionContainment containment) const
{
    const auto& triAsset = static_cast<const TriangulationAsset&>(asset);
    return triangulationPicker.pickFrustum(localFrustum, triAsset.getTriangulation(), containment);
}

void TriangulationAssetRayPicker::rasterizeForVisibility(const SelectionFrustum& localFrustum, const Asset& asset, uint32_t assetIndex, SelectionVisibilityBuffer& visibilityBuffer) const
{
    const auto& triAsset = static_cast<const TriangulationAsset&>(asset);
    triangulationPicker.rasterizeForVisibility(localFrustum, triAsset.getTriangulation(), assetIndex, visibilityBuffer);
}

std::shared_ptr<SubObjectSelection> TriangulationAssetRayPicker::buildVisibleSelection(const SelectionFrustum&  localFrustum,
                                                                                       const Asset&             asset,
                                                                                       RectSelectionContainment containment,
                                                                                       const std::set<size_t>&  visibleSubObjects) const
{
    const auto& triAsset = static_cast<const TriangulationAsset&>(asset);
    return triangulationPicker.buildVisibleSelection(localFrustum, triAsset.getTriangulation(), containment, visibleSubObjects);
}
