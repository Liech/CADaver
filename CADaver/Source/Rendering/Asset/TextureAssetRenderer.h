#pragma once

#include "../AssetMeshParams.h"
#include "../AssetRenderer.h"
#include "CADacomb/Core/Util/GUID.h"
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
class TextureAsset;
class TextureResource;

// Renders TextureAsset instances as double-sided textured quads in 3D space.
class TextureAssetRenderer : public AssetRenderer
{
  public:
    TextureAssetRenderer();
    virtual ~TextureAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void render(Renderer& renderer, GatedDatabase& gatedDatabase, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void initializeResources(Renderer& renderer);
    void uploadQuadVertices(const TextureAsset& textureAsset);
    void uploadTextureImage(Renderer& renderer, const TextureResource& resource);
    void rebuildPipeline(Renderer& renderer);

    CADacomb::GUID                                   assetId;
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    size_t                                           lastTransformStateRev  = std::numeric_limits<size_t>::max();
    bool                                             hasUploadedTexture     = false;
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
    glm::ivec2                                       lastResolution = glm::ivec2(0, 0);
    size_t                                           lastRevision   = 0;
    CADacomb::GUID                                   lastTextureGuid;
    size_t                                           lastTextureRevision = 0;
    bool                                             dirty               = true;
};
