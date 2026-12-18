#include "Rendering/Asset/VectorGraphicsAssetRenderer.h"

#include "CADacomb/Texture/Texture.h"
#include "CADacomb/Geometry/VectorGraphics/Rasterizer/VectorGraphicsRasterizer.h"
#include "CADacombRender/Texture/TextureImageConverter.h"
#include "Resources/VectorGraphics/VectorGraphicsAsset.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "Core/Snapshot/AssetSnapshot.h"
#include "Core/Snapshot/ProjectSnapshot.h"
#include "Rendering/Renderer.h"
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
    hasRenderableContent  = false;
    dirty                 = true;
}

void VectorGraphicsAssetRenderer::render(Renderer& renderer, GatedDatabase&, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    if (!vertShader)
    {
        initializeResources(renderer);
    }

    size_t currentStateRev = projectSnapshot.getStateRevision();
    bool   needsUpload     = dirty || assetSnapshot.getRevision() != lastRevision;
    bool   needsTransform  = currentStateRev != lastTransformStateRev;
    if (needsUpload || needsTransform)
    {
        std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
        if (!view || !view->isType<VectorGraphicsAsset>())
        {
            return;
        }
        const VectorGraphicsAsset& vectorAsset = view->get<VectorGraphicsAsset>();
        uploadedWorldTransform                 = vectorAsset.getWorldTransform();
        lastTransformStateRev                  = currentStateRev;
        hasRenderableContent                   = !vectorAsset.getVectorGraphics().isEmpty() || vectorAsset.getVectorGraphics().hasViewBox();

        if (needsUpload)
        {
            if (hasRenderableContent)
            {
                uploadQuadVertices(vectorAsset);
                uploadRasterizedImage(renderer, vectorAsset);
            }
            lastRevision = assetSnapshot.getRevision();
            dirty        = false;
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
    quadParams.params.wireframeMode  = assetSnapshot.isSelected() ? 1 : 0;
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

void VectorGraphicsAssetRenderer::uploadQuadVertices(const VectorGraphicsAsset& vectorAsset)
{
    const glm::dvec2& size  = vectorAsset.getWorldSize();
    float             halfW = static_cast<float>(size.x * 0.5);
    float             halfH = static_cast<float>(size.y * 0.5);
    glm::vec3         n(0.0f, 0.0f, 1.0f);

    std::vector<Vulcant::Toolkit::MeshVertex> vertices = {
        { glm::vec3(-halfW, -halfH, 0.0f), n, glm::vec3(0.0f, 1.0f, 0.0f) },
        {  glm::vec3(halfW, -halfH, 0.0f), n, glm::vec3(1.0f, 1.0f, 0.0f) },
        {  glm::vec3(halfW,  halfH, 0.0f), n, glm::vec3(1.0f, 0.0f, 0.0f) },
        { glm::vec3(-halfW, -halfH, 0.0f), n, glm::vec3(0.0f, 1.0f, 0.0f) },
        {  glm::vec3(halfW,  halfH, 0.0f), n, glm::vec3(1.0f, 0.0f, 0.0f) },
        { glm::vec3(-halfW,  halfH, 0.0f), n, glm::vec3(0.0f, 0.0f, 0.0f) }
    };

    vertexBuffer->uploadToGPU(vertices.data(), vertices.size(), 0);
}

void VectorGraphicsAssetRenderer::uploadRasterizedImage(Renderer& renderer, const VectorGraphicsAsset& vectorAsset)
{
    auto& device = renderer.getDevice();
    if (drawCmd)
    {
        drawCmd->wait();
    }

    constexpr uint32_t maxDimension = 1024;
    const glm::dvec2&  size         = vectorAsset.getWorldSize();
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

    CADacomb::Texture::Texture rasterized = CADacomb::VectorGraphics::VectorGraphicsRasterizer::rasterize(vectorAsset.getVectorGraphics(), rasterWidth, rasterHeight, glm::u8vec4(255, 255, 255, 255));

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
