#pragma once

#include "../AssetRenderer.h"
#include "CADacombRender/SVORaycast/Renderer/SVORaycastRenderer.h"
#include "CADacombRender/SVORaycast/TetraProxy/SVOTetraRaycastRenderer.h"
#include "Workspace/Preferences/SVOPreferences.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <chrono>
#include <limits>
#include <memory>

class Renderer;
class VoxelAsset1Bit;

// Renders 1-bit binary VoxelAsset1Bit instances using GPU SVO raycasting.
class VoxelAsset1BitRenderer : public AssetRenderer
{
  public:
    VoxelAsset1BitRenderer();
    explicit VoxelAsset1BitRenderer(std::shared_ptr<const VoxelAsset1Bit> asset);
    virtual ~VoxelAsset1BitRenderer();

    virtual void setAsset(const std::shared_ptr<const Asset>& asset) override;
    virtual void render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData) override;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void updateSelectionRaycast(Renderer& renderer);

    std::shared_ptr<const VoxelAsset1Bit>                      asset;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      raycastRenderer;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      selectionRaycastRenderer;
    std::unique_ptr<CADacomb::Render::SVOTetraRaycastRenderer> tetraRaycastRenderer;
    std::chrono::steady_clock::time_point                      wobbleStartTime = std::chrono::steady_clock::now();

    int            lastRenderMode         = -1;
    size_t         lastRevision           = 0;
    size_t         lastRebuildCounter     = 0;
    size_t         lastSelectionRevision  = std::numeric_limits<size_t>::max();
    size_t         lastPrefsStateRevision = std::numeric_limits<size_t>::max();
    SVOPreferences cachedSvoPrefs;
    bool           hasSelectionRaycastData = false;
    bool           dirty                   = true;
};
