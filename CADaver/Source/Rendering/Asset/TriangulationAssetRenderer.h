#pragma once

#include "../AssetMeshParams.h"
#include "../AssetRenderer.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Toolkit/Renderer/MeshRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "Vulcant/Toolkit/Shader/MeshShaderParams.h"

#include <glm/glm.hpp>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Vulcant
{
    class VulcantBuffer;
    class VulcantDevice;
    class VulcantGraphicCommand;
    class VulcantGraphicPipeline;
    class VulcantImage;
    class VulcantResource;
    class VulcantSet;
    class VulcantShader;
}

class AnimationResource;
class Asset;
class Renderer;
class SkeletonAsset;
class SkeletonOverlayRenderer;
class TriangleSubObjectSelection;
class TriangulationAsset;
class TriangulationSkinningResource;
class TriangulationSurfaceModule;

// Renders TriangulationAsset instances using modular Slang surface modifiers.
class TriangulationAssetRenderer : public AssetRenderer
{
  public:
    TriangulationAssetRenderer();
    TriangulationAssetRenderer(std::shared_ptr<const TriangulationAsset> asset);
    virtual ~TriangulationAssetRenderer();

    void setAsset(const std::shared_ptr<const Asset>& asset) override;
    void render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData) override;
    void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData) override;

    void rebuildVertices();

  private:
    void                                     initializeResources(Renderer& renderer);
    void                                     ensureModulePipeline(Renderer& renderer, TriangulationSurfaceModule& module);
    void                                     ensureSelectionMaskPipeline(Renderer& renderer, Vulcant::VulcantImage& maskImage);
    void                                     invalidatePipelines();
    TriangulationSurfaceModule*              resolveActiveModule(const Renderer& renderer, const Asset*& outResource) const;
    std::shared_ptr<const AnimationResource> resolveActiveAnimation(const Renderer& renderer) const;
    void                                     rebuildVerticesAtTime(const std::shared_ptr<const TriangulationSkinningResource>& skinning,
                                                                   const std::shared_ptr<const SkeletonAsset>&                 skeleton,
                                                                   const std::shared_ptr<const AnimationResource>&             activeAnimation,
                                                                   double                                                      animationTime,
                                                                   const TriangleSubObjectSelection*                           triangleSelection);
    void renderSkeletonOverlay(Renderer& renderer, const Vulcant::Toolkit::SceneData& sceneData, const std::shared_ptr<const AnimationResource>& activeAnimation, double currentTime);

    std::shared_ptr<const TriangulationAsset>                               asset;
    std::vector<std::unique_ptr<TriangulationSurfaceModule>>                surfaceModules;
    std::unique_ptr<SkeletonOverlayRenderer>                                skeletonOverlayRenderer;
    std::unique_ptr<Vulcant::VulcantShader>                                 vertShader;
    std::unique_ptr<Vulcant::VulcantShader>                                 selectionMaskFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline>                        selectionMaskPipeline;
    std::unique_ptr<Vulcant::VulcantSet>                                    selectionMaskDescriptorSet;
    std::map<std::string, std::unique_ptr<Vulcant::VulcantShader>>          fragShaders;
    std::map<std::string, std::unique_ptr<Vulcant::VulcantGraphicPipeline>> pipelines;
    std::map<std::string, std::unique_ptr<Vulcant::VulcantSet>>             descriptorSets;
    std::map<std::string, std::vector<Vulcant::VulcantResource*>>           lastSet1Resources;
    std::unique_ptr<Vulcant::VulcantBuffer>                                 sceneDataUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>                                 meshParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>                                 vertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>                                 indirectBuffer;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>                         drawCmd;
    std::vector<Vulcant::Toolkit::MeshVertex>                               cachedVertices;
    AssetMeshParams                                                         meshParams{};
    glm::ivec2                                                              lastResolution        = glm::ivec2(0, 0);
    const Vulcant::VulcantImage*                                            lastColorImage        = nullptr;
    const Vulcant::VulcantImage*                                            lastMaskImage         = nullptr;
    Vulcant::VulcantCullMode                                                lastCullMode          = Vulcant::VulcantCullMode::None;
    glm::vec3                                                               lastColor             = glm::vec3(0.0f);
    size_t                                                                  lastSelectionRevision = std::numeric_limits<size_t>::max();
    size_t                                                                  lastRevision          = 0;
    size_t                                                                  lastTimeStateRevision = std::numeric_limits<size_t>::max();
    double                                                                  cachedCurrentTime     = 0.0;
    CADacomb::GUID                                                          lastAnimationGuid;
    double                                                                  lastAnimationTime    = -1.0;
    uint32_t                                                                vertexCount          = 0;
    uint32_t                                                                vertexBufferCapacity = 0;
    bool                                                                    dirty                = true;
};
