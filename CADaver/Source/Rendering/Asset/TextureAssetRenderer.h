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

class RectRegionAsset;
class Renderer;
class TextureResource;

// Renders TextureResource instances hosted inside a RectRegionAsset as double-sided textured quads.
class TextureAssetRenderer final : public AssetRenderer
{
  public:
    TextureAssetRenderer();
    virtual ~TextureAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void setRegion(const CADacomb::GUID& regionId) override;
    void render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void initializeResources(Renderer& renderer);
    void uploadQuadVertices(const RectRegionAsset& rectRegion);
    void uploadTextureImage(Renderer& renderer, const TextureResource& resource);
    void rebuildPipeline(Renderer& renderer);

    CADacomb::GUID                                   assetId;
    CADacomb::GUID                                   regionId;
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
    glm::ivec2                                       lastResolution     = glm::ivec2(0, 0);
    size_t                                           lastRegionRevision = std::numeric_limits<size_t>::max();
    CADacomb::GUID                                   lastTextureGuid;
    size_t                                           lastTextureRevision = std::numeric_limits<size_t>::max();
    bool                                             dirty               = true;
};
