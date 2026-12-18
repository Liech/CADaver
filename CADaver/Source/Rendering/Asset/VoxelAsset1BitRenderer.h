#pragma once

#include "../AssetRenderer.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/GUID.h"
#include "CADacombRender/SVORaycast/Renderer/SVORaycastRenderer.h"
#include "CADacombRender/SVORaycast/TetraProxy/SVOTetraRaycastRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <chrono>
#include <glm/glm.hpp>
#include <limits>
#include <memory>

class AssetSnapshot;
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
    virtual void render(Renderer& renderer, GatedDatabase& gatedDatabase, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) override;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void updateSelectionRaycast(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot);

    CADacomb::GUID                                             assetId;
    CADacomb::AABB3                                            uploadedAABB;
    glm::dmat4                                                 uploadedWorldTransform = glm::dmat4(1.0);
    size_t                                                     lastTransformStateRev  = std::numeric_limits<size_t>::max();
    bool                                                       hasUploadedSvo         = false;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      raycastRenderer;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      selectionRaycastRenderer;
    std::unique_ptr<CADacomb::Render::SVOTetraRaycastRenderer> tetraRaycastRenderer;
    std::chrono::steady_clock::time_point                      wobbleStartTime = std::chrono::steady_clock::now();

    int            lastRenderMode         = -1;
    size_t         lastRevision           = 0;
    size_t         lastRebuildCounter     = 0;
    size_t         lastSelectionRevision   = std::numeric_limits<size_t>::max();
    bool           hasSelectionRaycastData = false;
    bool           dirty                   = true;
};
