#include "Rendering/Asset/TextureAssetRenderer.h"

#include "CADacombRender/Texture/TextureImageConverter.h"
#include "CADaverClient/Workspace/Selection/Selection.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Rendering/Renderer.h"
#include "Resources/Texture/TextureAsset.h"
#include "Resources/Texture/TextureResource.h"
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

TextureAssetRenderer::TextureAssetRenderer() {}

TextureAssetRenderer::~TextureAssetRenderer()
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

void TextureAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    hasUploadedTexture    = false;
    dirty                 = true;
}

void TextureAssetRenderer::render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences&, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    if (!vertShader)
    {
        initializeResources(renderer);
    }

    if (const auto* textureAsset = dynamic_cast<const TextureAsset*>(readView.tryGetAsset(assetId)))
    {
        std::shared_ptr<const TextureResource> linkedTex = readView.getProject().getLinkedTexture(assetId);
        if (!linkedTex)
        {
            hasUploadedTexture = false;
            return;
        }

        size_t currentTransformRev = readView.getTransformRevision();
        bool   textureChanged      = (linkedTex->getId() != lastTextureGuid) || (linkedTex->getRevision() != lastTextureRevision);
        bool   needsUpload         = dirty || textureAsset->getRevision() != lastRevision || textureChanged;
        bool   needsTransform      = currentTransformRev != lastTransformStateRev;

        if (needsUpload || needsTransform)
        {
            uploadedWorldTransform = textureAsset->getWorldTransform();
            lastTransformStateRev  = currentTransformRev;

            if (needsUpload)
            {
                if (linkedTex->getTexture().isEmpty())
                {
                    hasUploadedTexture = false;
                    return;
                }
                uploadQuadVertices(*textureAsset);
                uploadTextureImage(renderer, *linkedTex);
                lastRevision        = textureAsset->getRevision();
                lastTextureGuid     = linkedTex->getId();
                lastTextureRevision = linkedTex->getRevision();
                hasUploadedTexture  = true;
                dirty               = false;
            }
        }
    }

    if (!hasUploadedTexture)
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
    quadParams.params.wireframeMode  = selection.isSelected(assetId) ? 1 : 0;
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

void TextureAssetRenderer::initializeResources(Renderer& renderer)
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

void TextureAssetRenderer::uploadQuadVertices(const TextureAsset& textureAsset)
{
    const glm::dvec2& size  = textureAsset.getWorldSize();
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

void TextureAssetRenderer::uploadTextureImage(Renderer& renderer, const TextureResource& resource)
{
    auto& device = renderer.getDevice();
    if (drawCmd)
    {
        drawCmd->wait();
    }

    descriptorSet.reset();
    textureImage = CADacombRender::TextureImageConverter::toVulcantImage(device, resource.getTexture(), Vulcant::VulcantImageUsage::SampleOnly);

    std::vector<std::shared_ptr<Vulcant::VulcantResource>> set0 = { std::shared_ptr<Vulcant::VulcantResource>(sceneDataUbo->asResource()),
                                                                    std::shared_ptr<Vulcant::VulcantResource>(quadParamsUbo->asResource()) };
    std::vector<std::shared_ptr<Vulcant::VulcantResource>> set1 = { std::shared_ptr<Vulcant::VulcantResource>(textureImage->asResource()) };

    descriptorSet = device.createSet({ set0, set1 }, *fragShader);
}

void TextureAssetRenderer::rebuildPipeline(Renderer& renderer)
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
