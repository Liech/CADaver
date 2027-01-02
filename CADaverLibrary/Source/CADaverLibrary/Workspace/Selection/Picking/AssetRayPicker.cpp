#include "Workspace/Selection/Picking/AssetRayPicker.h"

AssetRayPicker::AssetRayPicker() {}

AssetRayPicker::~AssetRayPicker() {}

void AssetRayPicker::setProject(const Project*) {}

void AssetRayPicker::setRegion(const CADacomb::GUID&) {}

void AssetRayPicker::setPickPixelScale(double, double) {}

bool AssetRayPicker::supportsSubObjectFrustumPicking() const
{
    return false;
}

std::shared_ptr<SubObjectSelection> AssetRayPicker::pickFrustum(const SelectionFrustum&, const Asset&, RectSelectionContainment) const
{
    return nullptr;
}

void AssetRayPicker::rasterizeForVisibility(const SelectionFrustum&, const Asset&, uint32_t, SelectionVisibilityBuffer&) const {}

std::shared_ptr<SubObjectSelection> AssetRayPicker::buildVisibleSelection(const SelectionFrustum&, const Asset&, RectSelectionContainment, const std::set<size_t>&) const
{
    return nullptr;
}
