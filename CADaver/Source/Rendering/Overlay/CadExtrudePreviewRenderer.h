#pragma once

#include "Rendering/AssetMeshParams.h"
#include "Rendering/AssetOutlineParams.h"
#include "Rendering/Overlay/CadExtrudePreviewFaceCache.h"
#include "Vulcant/Toolkit/Renderer/MeshRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <limits>
#include <memory>
#include <vector>

namespace Vulcant
{
    class VulcantBuffer;
    class VulcantGraphicCommand;
    class VulcantGraphicPipeline;
    class VulcantSet;
    class VulcantShader;
}

class CadAsset;
class CadExtrudePreviewState;
class ProjectReadView;
class Renderer;

// Renders a real-time 3D mesh and wireframe preview for interactive CAD face extrusion.
class CadExtrudePreviewRenderer final
{
  public:
    CadExtrudePreviewRenderer();
    virtual ~CadExtrudePreviewRenderer();

    void render(Renderer& renderer, const ProjectReadView& readView, CadExtrudePreviewState& state, const Vulcant::Toolkit::SceneData& sceneData);
    void invalidatePipelines();

  private:
    void initializeResources(Renderer& renderer);
    void ensurePipelines(Renderer& renderer);
    void rebuildFaceCaches(const CadAsset& asset, CadExtrudePreviewState& state);
    void rebuildExtrudedGeometry(float distance);
    void appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1);

    std::unique_ptr<Vulcant::VulcantShader>          surfaceVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          surfaceFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> surfacePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             surfaceDescriptorSet;
    std::unique_ptr<Vulcant::VulcantShader>          outlineVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          outlineFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> outlinePipeline;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> xrayOutlinePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             outlineDescriptorSet;
    std::unique_ptr<Vulcant::VulcantBuffer>          sceneDataUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          meshParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          surfaceVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          surfaceIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>  drawCmd;
    std::vector<CadExtrudePreviewFaceCache>          faceCaches;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedSurfaceVertices;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedOutlineVertices;
    AssetMeshParams                                  meshParams{};
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    glm::ivec2                                       lastResolution         = glm::ivec2(0, 0);
    size_t                                           lastTargetRevision     = std::numeric_limits<size_t>::max();
    size_t                                           lastAssetRevision      = std::numeric_limits<size_t>::max();
    size_t                                           lastPreviewRevision    = std::numeric_limits<size_t>::max();
    uint32_t                                         surfaceVertexCount     = 0;
    uint32_t                                         outlineVertexCount     = 0;
};
