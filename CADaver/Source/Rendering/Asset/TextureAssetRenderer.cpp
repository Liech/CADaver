#include "Rendering/Asset/TextureAssetRenderer.h"

#include "CADacombRender/Texture/TextureImageConverter.h"
#include "Resources/Texture/TextureResource.h"
#include "Resources/Texture/TextureAsset.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"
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

void TextureAssetRenderer::render(Renderer& renderer, GatedDatabase&, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    std::optional<AssetSnapshot> linkedTexSnap = projectSnapshot.findLinkedAsset(assetId, "Texture");
    if (!linkedTexSnap.has_value())
    {
        return;
    }

    if (!vertShader)
    {
        initializeResources(renderer);
    }

    size_t currentStateRev = projectSnapshot.getStateRevision();
    bool   textureChanged  = (linkedTexSnap->getId() != lastTextureGuid) || (linkedTexSnap->getRevision() != lastTextureRevision);
    bool   needsUpload     = dirty || assetSnapshot.getRevision() != lastRevision || textureChanged;
    bool   needsTransform  = currentStateRev != lastTransformStateRev;

    if (needsUpload || needsTransform)
    {
        std::unique_ptr<BulkViewRAII> assetView = assetSnapshot.getBulkView();
        if (!assetView || !assetView->isType<TextureAsset>())
        {
            return;
        }
        const TextureAsset& textureAsset = assetView->get<TextureAsset>();
        uploadedWorldTransform           = textureAsset.getWorldTransform();
        lastTransformStateRev            = currentStateRev;

        if (needsUpload)
        {
            std::unique_ptr<BulkViewRAII> texView = linkedTexSnap->getBulkView();
            if (!texView || !texView->isType<TextureResource>() || texView->get<TextureResource>().getTexture().isEmpty())
            {
                hasUploadedTexture = false;
                return;
            }
            uploadQuadVertices(textureAsset);
            uploadTextureImage(renderer, texView->get<TextureResource>());
            lastRevision        = assetSnapshot.getRevision();
            lastTextureGuid     = linkedTexSnap->getId();
            lastTextureRevision = linkedTexSnap->getRevision();
            hasUploadedTexture  = true;
            dirty               = false;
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
