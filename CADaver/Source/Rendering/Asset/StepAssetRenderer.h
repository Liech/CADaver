#pragma once

#include "../AssetMeshParams.h"
#include "../AssetOutlineParams.h"
#include "../AssetRenderer.h"
#include "CADacomb/Geometry/CAD/ShapeIndex.h"
#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Toolkit/Renderer/MeshRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "Vulcant/Toolkit/Shader/MeshShaderParams.h"

#include <glm/glm.hpp>
#include <limits>
#include <memory>
#include <vector>

namespace Vulcant
{
    class VulcantBuffer;
    class VulcantGraphicCommand;
    class VulcantGraphicPipeline;
    class VulcantImage;
    class VulcantSet;
    class VulcantShader;
}

class CadAsset;
class CadEdgeSubObjectSelection;
class CadFaceSubObjectSelection;
class CadVertexSubObjectSelection;
class Renderer;

// Renders CadAsset surfaces, edge outlines, and subobject selection highlights using custom Slang pipelines.
class StepAssetRenderer final : public AssetRenderer
{
  public:
    StepAssetRenderer();
    virtual ~StepAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData) override;
    void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData) override;
    void renderSubObjectHighlights(Renderer& renderer, const Vulcant::Toolkit::SceneData& sceneData) override;

    void rebuildGeometry(const CadAsset&                    cadAsset,
                         const CadFaceSubObjectSelection*   faceSelection   = nullptr,
                         const CadEdgeSubObjectSelection*   edgeSelection   = nullptr,
                         const CadVertexSubObjectSelection* vertexSelection = nullptr);

  private:
    void initializeResources(Renderer& renderer);
    void ensurePipelines(Renderer& renderer);
    void ensureSelectionMaskPipeline(Renderer& renderer, Vulcant::VulcantImage& maskImage);
    void invalidatePipelines();
    void appendOutlineQuad(std::vector<Vulcant::Toolkit::MeshVertex>& target, const glm::vec3& p0, const glm::vec3& p1);
    void appendVertexMarkerQuad(std::vector<Vulcant::Toolkit::MeshVertex>& target, const glm::vec3& center);

    CADacomb::GUID                                   assetId;
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    size_t                                           lastTransformStateRev  = std::numeric_limits<size_t>::max();
    std::unique_ptr<Vulcant::VulcantShader>          surfaceVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          surfaceFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> surfacePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             surfaceDescriptorSet;
    std::unique_ptr<Vulcant::VulcantShader>          outlineVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          outlineFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> outlinePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             outlineDescriptorSet;
    std::unique_ptr<Vulcant::VulcantSet>             highlightOutlineDescriptorSet;
    std::unique_ptr<Vulcant::VulcantSet>             baseVertexDescriptorSet;
    std::unique_ptr<Vulcant::VulcantSet>             highlightVertexDescriptorSet;
    std::unique_ptr<Vulcant::VulcantShader>          selectionMaskFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> selectionMaskPipeline;
    std::unique_ptr<Vulcant::VulcantSet>             selectionMaskDescriptorSet;
    std::unique_ptr<Vulcant::VulcantBuffer>          sceneDataUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          meshParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          highlightOutlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          baseVertexParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          highlightVertexParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          surfaceVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          surfaceIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          highlightOutlineVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          highlightOutlineIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          baseVertexVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          baseVertexIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          highlightVertexVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          highlightVertexIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>  drawCmd;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedSurfaceVertices;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedOutlineVertices;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedHighlightOutlineVertices;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedBaseVertexVertices;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedHighlightVertexVertices;
    CADacomb::CAD::ShapeIndex                        cachedShapeIndex;
    AssetMeshParams                                  meshParams{};
    glm::ivec2                                       lastResolution              = glm::ivec2(0, 0);
    const Vulcant::VulcantImage*                     lastMaskImage               = nullptr;
    Vulcant::VulcantCullMode                         lastCullMode                = Vulcant::VulcantCullMode::None;
    glm::vec3                                        lastColor                   = glm::vec3(0.0f);
    size_t                                           lastRevision                = 0;
    size_t                                           lastShapeIndexRevision      = std::numeric_limits<size_t>::max();
    size_t                                           lastSelectionRevision       = std::numeric_limits<size_t>::max();
    uint32_t                                         surfaceVertexCount          = 0;
    uint32_t                                         outlineVertexCount          = 0;
    uint32_t                                         highlightOutlineVertexCount = 0;
    uint32_t                                         baseVertexCount             = 0;
    uint32_t                                         highlightVertexCount        = 0;
    bool                                             dirty                       = true;
};
