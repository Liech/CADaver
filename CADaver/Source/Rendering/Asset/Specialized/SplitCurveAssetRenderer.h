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

class Renderer;
class SplitCurveAsset;

// Renders SplitCurveAsset sub-curves in alternating colors with split boundary tick marks.
class SplitCurveAssetRenderer final : public AssetRenderer
{
  public:
    SplitCurveAssetRenderer();
    virtual ~SplitCurveAssetRenderer();

    void setAsset(const CADacomb::GUID& assetId) override;
    void render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    void initializeResources(Renderer& renderer);
    void ensurePipeline(Renderer& renderer);
    void invalidatePipeline();
    void rebuildGeometry(const ProjectReadView& readView, const SplitCurveAsset& splitAsset);
    void appendOutlineQuad(std::vector<Vulcant::Toolkit::MeshVertex>& target, const glm::vec3& p0, const glm::vec3& p1);

    CADacomb::GUID                                   assetId;
    glm::dmat4                                       uploadedWorldTransform = glm::dmat4(1.0);
    std::unique_ptr<Vulcant::VulcantShader>          outlineVertShader;
    std::unique_ptr<Vulcant::VulcantShader>          outlineFragShader;
    std::unique_ptr<Vulcant::VulcantGraphicPipeline> outlinePipeline;
    std::unique_ptr<Vulcant::VulcantSet>             evenDescriptorSet;
    std::unique_ptr<Vulcant::VulcantSet>             oddDescriptorSet;
    std::unique_ptr<Vulcant::VulcantBuffer>          sceneDataUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          evenOutlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          oddOutlineParamsUbo;
    std::unique_ptr<Vulcant::VulcantBuffer>          evenVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          evenIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          oddVertexBuffer;
    std::unique_ptr<Vulcant::VulcantBuffer>          oddIndirectBuffer;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>  drawCmd;
    std::vector<Vulcant::Toolkit::MeshVertex>        evenVertices;
    std::vector<Vulcant::Toolkit::MeshVertex>        oddVertices;
    glm::ivec2                                       lastResolution = glm::ivec2(0, 0);
    size_t                                           lastSignature  = std::numeric_limits<size_t>::max();
    uint32_t                                         evenCount      = 0;
    uint32_t                                         oddCount       = 0;
    bool                                             dirty          = true;
};
