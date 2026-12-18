#pragma once

#include "Rendering/AssetOutlineParams.h"
#include "Rendering/AssetRenderer.h"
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

class CurveAsset;
class Renderer;

// Renders CurveAsset 3D curves and wires using screen-space thickness outline quads.
class CurveAssetRenderer : public AssetRenderer
{
  public:
    CurveAssetRenderer();
    virtual ~CurveAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void render(Renderer& renderer, GatedDatabase& gatedDatabase, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void initializeResources(Renderer& renderer);
    void ensurePipeline(Renderer& renderer);
    void invalidatePipeline();
    void rebuildGeometry(const CurveAsset& curveAsset);
    void appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1);

    CADacomb::GUID                                   assetId;
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    glm::vec3                                        uploadedLineColor      = glm::vec3(1.0f);
    size_t                                           lastTransformStateRev  = std::numeric_limits<size_t>::max();
    std::unique_ptr<Vulcant::VulcantShader>          outlineVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          outlineFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> outlinePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             outlineDescriptorSet;
    std::unique_ptr<Vulcant::VulcantBuffer>          sceneDataUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          outlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          vertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          indirectBuffer;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>  drawCmd;
    std::vector<Vulcant::Toolkit::MeshVertex>        cachedVertices;
    glm::ivec2                                       lastResolution = glm::ivec2(0, 0);
    size_t                                           lastRevision   = std::numeric_limits<size_t>::max();
    uint32_t                                         vertexCount    = 0;
    bool                                             dirty          = true;
};
