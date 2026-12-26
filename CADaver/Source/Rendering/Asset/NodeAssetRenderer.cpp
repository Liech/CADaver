#include "Rendering/Asset/NodeAssetRenderer.h"

#include "Cad/CadOutline_frag.h"
#include "Cad/CadOutline_vert.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Workspace/SceneGraph/NodeAsset.h"
#include "Rendering/Renderer.h"
#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicPipeline.h"
#include "Vulcant/Interface/Graphic/VulcantRasterizationConfig.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantShader.h"

NodeAssetRenderer::NodeAssetRenderer() {}

NodeAssetRenderer::~NodeAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    invalidatePipeline();
}

void NodeAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
}

void NodeAssetRenderer::initializeResources(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    sceneDataUbo                   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    outlineParamsUbo               = device.createUniform(1, sizeof(AssetOutlineParams));
    indirectBuffer                 = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);

    auto oVertSpirv   = std::vector<uint32_t>(CadOutline_vert_spirv, CadOutline_vert_spirv + CadOutline_vert_spirv_sizeInBytes / sizeof(uint32_t));
    auto oFragSpirv   = std::vector<uint32_t>(CadOutline_frag_spirv, CadOutline_frag_spirv + CadOutline_frag_spirv_sizeInBytes / sizeof(uint32_t));
    outlineVertShader = device.createShader(oVertSpirv);
    outlineFragShader = device.createShader(oFragSpirv);

    drawCmd = device.createGraphicCommand();

    buildGeometry();
    vertexBuffer = device.createVertexBuffer(vertexCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
    vertexBuffer->uploadToGPU(cachedVertices.data(), vertexCount, 0);
    uint32_t indirectCmd[4] = { vertexCount, 1u, 0u, 0u };
    indirectBuffer->uploadToGPU(indirectCmd, 1);
}

void NodeAssetRenderer::ensurePipeline(Renderer& renderer)
{
    Vulcant::VulcantDevice&             device           = renderer.getDevice();
    std::vector<Vulcant::VulcantImage*> colorAttachments = { &renderer.getColor(), &renderer.getNormal() };

    if (!outlinePipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders = { outlineFragShader.get(), outlineVertShader.get() };
        Vulcant::VulcantRasterizationConfig  rasterConfig;
        rasterConfig.setCullMode(Vulcant::VulcantCullMode::None);
        rasterConfig.setClear(false);
        outlinePipeline = device.createVulcanGraphicPipeline(shaders, colorAttachments, &renderer.getDepth(), nullptr, rasterConfig);
    }

    if (!outlineDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), outlineParamsUbo->asResource() });
        outlineDescriptorSet = device.createSet(sets, *outlineFragShader);
    }
}

void NodeAssetRenderer::invalidatePipeline()
{
    outlineDescriptorSet.reset();
    outlinePipeline.reset();
}

void NodeAssetRenderer::appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1)
{
    Vulcant::Toolkit::MeshVertex v00{ p0, p1, glm::vec3(-1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v01{ p0, p1, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v10{ p1, p0, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v11{ p1, p0, glm::vec3(-1.0f, 0.0f, 0.0f) };

    cachedVertices.push_back(v00);
    cachedVertices.push_back(v01);
    cachedVertices.push_back(v11);

    cachedVertices.push_back(v00);
    cachedVertices.push_back(v11);
    cachedVertices.push_back(v10);
}

void NodeAssetRenderer::buildGeometry()
{
    cachedVertices.clear();

    const float axisLen = 0.25f;
    const float tip     = 0.08f;

    appendOutlineQuad(glm::vec3(-axisLen, 0.0f, 0.0f), glm::vec3(axisLen, 0.0f, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, -axisLen, 0.0f), glm::vec3(0.0f, axisLen, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, 0.0f, -axisLen), glm::vec3(0.0f, 0.0f, axisLen));

    appendOutlineQuad(glm::vec3(tip, 0.0f, 0.0f), glm::vec3(0.0f, tip, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, tip, 0.0f), glm::vec3(-tip, 0.0f, 0.0f));
    appendOutlineQuad(glm::vec3(-tip, 0.0f, 0.0f), glm::vec3(0.0f, -tip, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, -tip, 0.0f), glm::vec3(tip, 0.0f, 0.0f));

    vertexCount = static_cast<uint32_t>(cachedVertices.size());
}

void NodeAssetRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    glm::ivec2 targetRes = renderer.getColor().getResolution();
    if (targetRes.x <= 0 || targetRes.y <= 0)
    {
        return;
    }

    if (!outlineVertShader)
    {
        initializeResources(renderer);
    }

    if (lastResolution != targetRes)
    {
        invalidatePipeline();
        lastResolution = targetRes;
    }

    if (vertexCount == 0 || !vertexBuffer || !drawCmd)
    {
        return;
    }

    size_t currentStateRev = projectSnapshot.getStateRevision();
    if (currentStateRev != lastTransformStateRev)
    {
        std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
        if (!view || !view->isType<NodeAsset>())
        {
            return;
        }
        uploadedWorldTransform = view->get<NodeAsset>().getWorldTransform();
        lastTransformStateRev  = currentStateRev;
    }

    bool               isSelected = assetSnapshot.isSelected();
    glm::vec3          color      = isSelected ? glm::vec3(1.0f, 0.58f, 0.08f) : glm::vec3(0.85f, 0.90f, 0.95f);
    AssetOutlineParams outlineParams;
    outlineParams.lineColor    = glm::vec4(color, 1.0f);
    outlineParams.viewportSize = glm::vec2(targetRes);
    outlineParams.setTransformation(uploadedWorldTransform);

    sceneDataUbo->uploadToGPU(&sceneData, 1);
    outlineParamsUbo->uploadToGPU(&outlineParams, 1);

    ensurePipeline(renderer);

    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*outlinePipeline);
    drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
    drawCmd->drawIndirect(*indirectBuffer, outlineDescriptorSet.get(), vertexBuffer.get());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}
