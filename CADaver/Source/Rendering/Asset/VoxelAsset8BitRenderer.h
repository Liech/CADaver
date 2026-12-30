#pragma once

#include "../AssetRenderer.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/GUID.h"

#include <chrono>
#include <glm/glm.hpp>
#include <limits>
#include <memory>

namespace CADacomb::Render
{
    class SVORaycastRenderer;
    class SVOTetraRaycastRenderer;
}

namespace Vulcant::Toolkit
{
    struct SceneData;
}

class Renderer;

// Renders 8-bit indexed Voxel8BitResource instances using GPU SVO raycasting within a host BoxRegionAsset.
class VoxelAsset8BitRenderer final : public AssetRenderer
{
  public:
    VoxelAsset8BitRenderer();
    virtual ~VoxelAsset8BitRenderer();

    virtual void setAsset(const CADacomb::GUID& assetId) override;
    virtual void setRegion(const CADacomb::GUID& regionId) override;
    virtual void render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData) override;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void updateSelectionRaycast(Renderer& renderer, const Selection& selection);
    void syncColorTable(const ProjectReadView& readView, bool forceUpload);

    CADacomb::GUID                                             assetId;
    CADacomb::GUID                                             regionId;
    CADacomb::AABB3                                            uploadedAABB;
    glm::dmat4                                                 uploadedWorldTransform = glm::dmat4(1.0);
    size_t                                                     lastTransformStateRev  = std::numeric_limits<size_t>::max();
    bool                                                       hasUploadedSvo         = false;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      raycastRenderer;
    std::unique_ptr<CADacomb::Render::SVORaycastRenderer>      selectionRaycastRenderer;
    std::unique_ptr<CADacomb::Render::SVOTetraRaycastRenderer> tetraRaycastRenderer;
    std::chrono::steady_clock::time_point                      wobbleStartTime = std::chrono::steady_clock::now();

    CADacomb::GUID lastColorTableGuid;
    int            lastRenderMode          = -1;
    size_t         lastRevision            = 0;
    size_t         lastRegionRevision      = 0;
    size_t         lastRebuildCounter      = 0;
    size_t         lastSelectionRevision   = std::numeric_limits<size_t>::max();
    size_t         lastColorTableRevision  = std::numeric_limits<size_t>::max();
    float          lastPixelLodScale       = 1.0f;
    uint32_t       lastMaxDepth            = 0;
    bool           lastColorTableActive    = false;
    bool           hasSelectionRaycastData = false;
    bool           dirty                   = true;
};
