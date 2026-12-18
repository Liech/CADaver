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
class VoxelAsset8Bit;

// Renders 8-bit indexed VoxelAsset8Bit instances using GPU SVO raycasting with optional ColorTable palette.
class VoxelAsset8BitRenderer : public AssetRenderer
{
  public:
    VoxelAsset8BitRenderer();
    virtual ~VoxelAsset8BitRenderer();

    virtual void setAsset(const CADacomb::GUID& assetId) override;
    virtual void render(Renderer& renderer, GatedDatabase& gatedDatabase, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) override;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void updateSelectionRaycast(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot);
    void syncColorTable(const ProjectSnapshot& projectSnapshot, bool forceUpload);

    CADacomb::GUID                                             assetId;
    CADacomb::AABB3                                            uploadedAABB;
    glm::dmat4                                                 uploadedWorldTransform = glm::dmat4(1.0);
    size_t                                                     lastTransformStateRev  = std::numeric_limits<size_t>::max();
    bool                                                       hasUploadedSvo         = false;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      raycastRenderer;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      selectionRaycastRenderer;
    std::unique_ptr<CADacomb::Render::SVOTetraRaycastRenderer> tetraRaycastRenderer;
    std::chrono::steady_clock::time_point                      wobbleStartTime = std::chrono::steady_clock::now();

    CADacomb::GUID lastColorTableGuid;
    int            lastRenderMode         = -1;
    size_t         lastRevision           = 0;
    size_t         lastRebuildCounter     = 0;
    size_t         lastSelectionRevision  = std::numeric_limits<size_t>::max();
    size_t         lastColorTableRevision  = std::numeric_limits<size_t>::max();
    bool           lastColorTableActive    = false;
    bool           hasSelectionRaycastData = false;
    bool           dirty                   = true;
};
