#pragma once

#include "../AssetRenderer.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacombRender/SDFRaycast/SdfRaycastRenderer.h"
#include "Workspace/Preferences/SdfPreferences.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <limits>
#include <memory>
#include <string>

namespace Polyglot
{
    class Node;
}

class Renderer;
class SdfAsset;

// Renders SdfAsset instances using GPU sphere-tracing via CADacomb::Render::SdfRaycastRenderer.
class SdfAssetRenderer : public AssetRenderer
{
  public:
    SdfAssetRenderer();
    explicit SdfAssetRenderer(std::shared_ptr<const SdfAsset> asset);
    virtual ~SdfAssetRenderer();

    virtual void setAsset(const std::shared_ptr<const Asset>& asset) override;
    virtual void render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    static void applyInputsFromNode(CADacomb::Sdf& targetSdf, const Polyglot::Node& node);

    std::shared_ptr<const SdfAsset>                       asset;
    std::unique_ptr<CADacomb::Render::SdfRaycastRenderer> raycastRenderer;
    size_t                                                lastStateRevision     = std::numeric_limits<size_t>::max();
    bool                                                  cachedIsAttachedChild = false;
    CADacomb::AABB3                                       cachedBounds;
    SdfPreferences                                        cachedSdfPrefs;
};
