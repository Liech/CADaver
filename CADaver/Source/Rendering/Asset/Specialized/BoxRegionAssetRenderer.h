#pragma once

#include "CADacomb/Core/Util/AABB3.h"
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

class Renderer;

// Renders the 12 wireframe edges of a BoxRegionAsset using screen-space outline quads.
class BoxRegionAssetRenderer final : public AssetRenderer
{
  public:
    BoxRegionAssetRenderer();
    virtual ~BoxRegionAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void initializeResources(Renderer& renderer);
    void ensurePipeline(Renderer& renderer);
    void invalidatePipeline();
    void buildGeometry(const CADacomb::AABB3& bounds);
    void appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1);

    CADacomb::GUID                                   assetId;
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    size_t                                           lastRevision           = std::numeric_limits<size_t>::max();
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
    uint32_t                                         vertexCount    = 0;
};
