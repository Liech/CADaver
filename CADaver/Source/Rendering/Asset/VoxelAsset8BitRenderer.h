#pragma once

#include "../AssetRenderer.h"
#include "CADacomb/Core/Util/GUID.h"
#include "CADacombRender/SVORaycast/Renderer/SVORaycastRenderer.h"
#include "CADacombRender/SVORaycast/TetraProxy/SVOTetraRaycastRenderer.h"
#include "Workspace/Preferences/SVOPreferences.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <chrono>
#include <limits>
#include <memory>

class Renderer;
class VoxelAsset8Bit;

// Renders 8-bit indexed VoxelAsset8Bit instances using GPU SVO raycasting with optional ColorTable palette.
class VoxelAsset8BitRenderer : public AssetRenderer
{
  public:
    VoxelAsset8BitRenderer();
    explicit VoxelAsset8BitRenderer(std::shared_ptr<const VoxelAsset8Bit> asset);
    virtual ~VoxelAsset8BitRenderer();

    virtual void setAsset(const std::shared_ptr<const Asset>& asset) override;
    virtual void render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData) override;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void updateSelectionRaycast(Renderer& renderer);
    void syncColorTable(Renderer& renderer, bool forceUpload);

    std::shared_ptr<const VoxelAsset8Bit>                      asset;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      raycastRenderer;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      selectionRaycastRenderer;
    std::unique_ptr<CADacomb::Render::SVOTetraRaycastRenderer> tetraRaycastRenderer;
    std::chrono::steady_clock::time_point                      wobbleStartTime = std::chrono::steady_clock::now();

    CADacomb::GUID lastColorTableGuid;
    int            lastRenderMode         = -1;
    size_t         lastRevision           = 0;
    size_t         lastRebuildCounter     = 0;
    size_t         lastSelectionRevision  = std::numeric_limits<size_t>::max();
    size_t         lastColorTableRevision = std::numeric_limits<size_t>::max();
    size_t         lastPrefsStateRevision = std::numeric_limits<size_t>::max();
    SVOPreferences cachedSvoPrefs;
    bool           lastColorTableActive    = false;
    bool           hasSelectionRaycastData = false;
    bool           dirty                   = true;
};
