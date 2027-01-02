#include "AssetRenderer.h"

AssetRenderer::AssetRenderer() {}

AssetRenderer::~AssetRenderer() {}

void AssetRenderer::setAsset(const CADacomb::GUID&) {}

void AssetRenderer::setRegion(const CADacomb::GUID&) {}

void AssetRenderer::renderSelectionMask(Renderer&, Vulcant::VulcantImage&, const Vulcant::Toolkit::SceneData&) {}

void AssetRenderer::renderSubObjectHighlights(Renderer&, const Vulcant::Toolkit::SceneData&) {}
