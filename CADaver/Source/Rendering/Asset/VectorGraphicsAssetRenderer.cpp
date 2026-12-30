#include "Rendering/Asset/VectorGraphicsAssetRenderer.h"

#include "CADacomb/Geometry/VectorGraphics/VectorGraphicsRasterizer.h"
#include "CADacomb/Texture/Texture.h"
#include "CADacombRender/TextureImageConverter.h"
#include "CADaverClient/Workspace/Selection.h"
#include "Core/Execution/ProjectReadView.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Rendering/Renderer.h"
#include "Resources/VectorGraphics/VectorGraphicsResource.h"
#include "Texture/TextureQuad_frag.h"
#include "Texture/TextureQuad_vert.h"
#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicPipeline.h"
#include "Vulcant/Interface/Graphic/VulcantRasterizationConfig.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Resource/VulcantImageUsage.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantShader.h"

#include <algorithm>
#include <cmath>

VectorGraphicsAssetRenderer::VectorGraphicsAssetRenderer() {}

VectorGraphicsAssetRenderer::~VectorGraphicsAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    descriptorSet.reset();
    pipeline.reset();
    fragShader.reset();
    vertShader.reset();
    textureImage.reset();
}

void VectorGraphicsAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    lastRevision          = std::numeric_limits<size_t>::max();
    hasRenderableContent  = false;
    dirty                 = true;
}

void VectorGraphicsAssetRenderer::setRegion(const CADacomb::GUID& newRegionId)
{
    regionId              = newRegionId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    lastRegionRevision    = std::numeric_limits<size_t>::max();
    dirty                 = true;
}

void VectorGraphicsAssetRenderer::render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences&, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty() || regionId.isEmpty())
    {
        return;
    }

    if (!vertShader)
    {
        initializeResources(renderer);
    }

    const auto* vectorResource = dynamic_cast<const VectorGraphicsResource*>(readView.tryGetAsset(assetId));
    const auto* rectRegion     = dynamic_cast<const RectRegionAsset*>(readView.tryGetAsset(regionId));
    if (vectorResource && rectRegion)
    {
        size_t currentTransformRev = readView.getTransformRevision();
        bool   regionChanged       = dirty || rectRegion->getRevision() != lastRegionRevision;
        bool   contentChanged      = dirty || vectorResource->getRevision() != lastRevision;
        bool   needsUpload         = regionChanged || contentChanged;
        bool   needsTransform      = needsUpload || currentTransformRev != lastTransformStateRev;
        if (needsTransform)
        {
            uploadedWorldTransform = rectRegion->getWorldTransform();
            lastTransformStateRev  = currentTransformRev;
        }

        if (needsUpload)
        {
            hasRenderableContent = !vectorResource->getVectorGraphics().isEmpty() || vectorResource->getVectorGraphics().hasViewBox();
            if (hasRenderableContent)
            {
                uploadQuadVertices(*rectRegion);
                uploadRasterizedImage(renderer, *vectorResource, *rectRegion);
            }
            lastRevision       = vectorResource->getRevision();
            lastRegionRevision = rectRegion->getRevision();
            dirty              = false;
        }
    }

    if (!hasRenderableContent)
    {
        return;
    }

    glm::ivec2 currentResolution = renderer.getColor().getResolution();
    if (!pipeline || currentResolution != lastResolution)
    {
        rebuildPipeline(renderer);
        lastResolution = currentResolution;
    }

    if (!textureImage || !descriptorSet || !pipeline || !drawCmd)
    {
        return;
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);

    quadParams.params.wireframeColor = glm::vec4(1.0f, 0.65f, 0.1f, 1.0f);
    quadParams.params.wireframeMode  = selection.isSelected(assetId, regionId) ? 1 : 0;
    quadParams.setTransformation(uploadedWorldTransform);
    quadParamsUbo->uploadToGPU(&quadParams, 1);

    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*pipeline);
    drawCmd->setViewportAndScissor(glm::uvec2(currentResolution.x, currentResolution.y));
    drawCmd->drawIndirect(*indirectBuffer, descriptorSet.get(), vertexBuffer.get());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}

void VectorGraphicsAssetRenderer::initializeResources(Renderer& renderer)
{
    auto& device = renderer.getDevice();

    std::vector<uint32_t> vertSpirv(TextureQuad_vert_spirv, TextureQuad_vert_spirv + (sizeof(TextureQuad_vert_spirv) / sizeof(uint32_t)));
    std::vector<uint32_t> fragSpirv(TextureQuad_frag_spirv, TextureQuad_frag_spirv + (sizeof(TextureQuad_frag_spirv) / sizeof(uint32_t)));
    vertShader = device.createShader(vertSpirv);
    fragShader = device.createShader(fragSpirv);

    sceneDataUbo   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    quadParamsUbo  = device.createUniform(1, sizeof(AssetMeshParams));
    vertexBuffer   = device.createVertexBuffer(6, sizeof(Vulcant::Toolkit::MeshVertex), false);
    indirectBuffer = device.createIndirectBuffer(1, 16, false);
    drawCmd        = device.createGraphicCommand();

    uint32_t drawArgs[4] = { 6u, 1u, 0u, 0u };
    indirectBuffer->uploadToGPU(drawArgs, 1);
}

void VectorGraphicsAssetRenderer::uploadQuadVertices(const RectRegionAsset& rectRegion)
{
    const AABB2& bounds = rectRegion.getBounds();
    float        minX   = static_cast<float>(bounds.getMin().x);
    float        minY   = static_cast<float>(bounds.getMin().y);
    float        maxX   = static_cast<float>(bounds.getMax().x);
    float        maxY   = static_cast<float>(bounds.getMax().y);
    glm::vec3    n(0.0f, 0.0f, 1.0f);

    std::vector<Vulcant::Toolkit::MeshVertex> vertices = {
        { glm::vec3(minX, minY, 0.0f), n, glm::vec3(0.0f, 1.0f, 0.0f) },
        { glm::vec3(maxX, minY, 0.0f), n, glm::vec3(1.0f, 1.0f, 0.0f) },
        { glm::vec3(maxX, maxY, 0.0f), n, glm::vec3(1.0f, 0.0f, 0.0f) },
        { glm::vec3(minX, minY, 0.0f), n, glm::vec3(0.0f, 1.0f, 0.0f) },
        { glm::vec3(maxX, maxY, 0.0f), n, glm::vec3(1.0f, 0.0f, 0.0f) },
        { glm::vec3(minX, maxY, 0.0f), n, glm::vec3(0.0f, 0.0f, 0.0f) }
    };

    vertexBuffer->uploadToGPU(vertices.data(), vertices.size(), 0);
}

void VectorGraphicsAssetRenderer::uploadRasterizedImage(Renderer& renderer, const VectorGraphicsResource& vectorResource, const RectRegionAsset& rectRegion)
{
    auto& device = renderer.getDevice();
    if (drawCmd)
    {
        drawCmd->wait();
    }

    constexpr uint32_t maxDimension = 1024;
    glm::dvec2         size         = rectRegion.getBounds().getSize();
    uint32_t           rasterWidth  = maxDimension;
    uint32_t           rasterHeight = maxDimension;
    if (size.x > 1e-9 && size.y > 1e-9)
    {
        if (size.x >= size.y)
        {
            rasterWidth  = maxDimension;
            rasterHeight = std::max(1u, static_cast<uint32_t>(std::round(static_cast<double>(maxDimension) * (size.y / size.x))));
        }
        else
        {
            rasterHeight = maxDimension;
            rasterWidth  = std::max(1u, static_cast<uint32_t>(std::round(static_cast<double>(maxDimension) * (size.x / size.y))));
        }
    }

    CADacomb::Texture::Texture rasterized =
      CADacomb::VectorGraphics::VectorGraphicsRasterizer::rasterize(vectorResource.getVectorGraphics(), rasterWidth, rasterHeight, glm::u8vec4(255, 255, 255, 255));

    descriptorSet.reset();
    textureImage = CADacombRender::TextureImageConverter::toVulcantImage(device, rasterized, Vulcant::VulcantImageUsage::SampleOnly);

    std::vector<std::shared_ptr<Vulcant::VulcantResource>> set0 = { std::shared_ptr<Vulcant::VulcantResource>(sceneDataUbo->asResource()),
                                                                    std::shared_ptr<Vulcant::VulcantResource>(quadParamsUbo->asResource()) };
    std::vector<std::shared_ptr<Vulcant::VulcantResource>> set1 = { std::shared_ptr<Vulcant::VulcantResource>(textureImage->asResource()) };

    descriptorSet = device.createSet({ set0, set1 }, *fragShader);
}

void VectorGraphicsAssetRenderer::rebuildPipeline(Renderer& renderer)
{
    auto& device = renderer.getDevice();
    if (drawCmd)
    {
        drawCmd->wait();
    }

    Vulcant::VulcantRasterizationConfig config;
    config.setCullMode(Vulcant::VulcantCullMode::None);
    config.setClear(false);

    pipeline = device.createVulcanGraphicPipeline({ fragShader.get(), vertShader.get() }, { &renderer.getColor(), &renderer.getNormal() }, &renderer.getDepth(), nullptr, config);
    drawCmd  = device.createGraphicCommand();
}
