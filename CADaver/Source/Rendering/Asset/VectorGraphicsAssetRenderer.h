#pragma once

#include "../AssetMeshParams.h"
#include "../AssetRenderer.h"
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
    class VulcantImage;
    class VulcantSet;
    class VulcantShader;
}

class Renderer;
class VectorGraphicsAsset;

// Renders VectorGraphicsAsset instances as rasterized double-sided quads in 3D space.
class VectorGraphicsAssetRenderer : public AssetRenderer
{
  public:
    VectorGraphicsAssetRenderer();
    virtual ~VectorGraphicsAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void render(Renderer& renderer, GatedDatabase& gatedDatabase, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void initializeResources(Renderer& renderer);
    void uploadQuadVertices(const VectorGraphicsAsset& vectorAsset);
    void uploadRasterizedImage(Renderer& renderer, const VectorGraphicsAsset& vectorAsset);
    void rebuildPipeline(Renderer& renderer);

    CADacomb::GUID                                   assetId;
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    size_t                                           lastTransformStateRev  = std::numeric_limits<size_t>::max();
    bool                                             hasRenderableContent   = false;
    std::unique_ptr<Vulcant::VulcantShader>          vertShader;
    std::unique_ptr<Vulcant::VulcantShader>          fragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> pipeline;
    std::unique_ptr<Vulcant::VulcantSet>             descriptorSet;
    std::unique_ptr<Vulcant::VulcantBuffer>          sceneDataUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          quadParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          vertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          indirectBuffer;
    std::unique_ptr<Vulcant::VulcantImage>           textureImage;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>  drawCmd;
    AssetMeshParams                                  quadParams{};
    glm::ivec2                                       lastResolution             = glm::ivec2(0, 0);
    size_t                                           lastRevision   = 0;
    bool                                             dirty          = true;
};
