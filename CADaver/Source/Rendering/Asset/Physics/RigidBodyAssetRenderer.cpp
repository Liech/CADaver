#include "Rendering/Asset/Physics/RigidBodyAssetRenderer.h"

#include "Cad/CadOutline_frag.h"
#include "Cad/CadOutline_vert.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Physics/RigidBody/RigidBodyAsset.h"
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

RigidBodyAssetRenderer::RigidBodyAssetRenderer() {}

RigidBodyAssetRenderer::~RigidBodyAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    invalidatePipeline();
}

void RigidBodyAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
}

void RigidBodyAssetRenderer::initializeResources(Renderer& renderer)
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

void RigidBodyAssetRenderer::ensurePipeline(Renderer& renderer)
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

void RigidBodyAssetRenderer::invalidatePipeline()
{
    outlineDescriptorSet.reset();
    outlinePipeline.reset();
}

void RigidBodyAssetRenderer::appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1)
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

void RigidBodyAssetRenderer::buildGeometry()
{
    cachedVertices.clear();

    const float axisLen = 0.28f;
    const float tip     = 0.11f;

    // 3D origin axis cross
    appendOutlineQuad(glm::vec3(-axisLen, 0.0f, 0.0f), glm::vec3(axisLen, 0.0f, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, -axisLen, 0.0f), glm::vec3(0.0f, axisLen, 0.0f));
    appendOutlineQuad(glm::vec3(0.0f, 0.0f, -axisLen), glm::vec3(0.0f, 0.0f, axisLen));

    // Octahedron center marker (distinct from NodeAsset's planar diamond)
    glm::vec3 px(tip, 0.0f, 0.0f);
    glm::vec3 nx(-tip, 0.0f, 0.0f);
    glm::vec3 py(0.0f, tip, 0.0f);
    glm::vec3 ny(0.0f, -tip, 0.0f);
    glm::vec3 pz(0.0f, 0.0f, tip);
    glm::vec3 nz(0.0f, 0.0f, -tip);

    appendOutlineQuad(px, py);
    appendOutlineQuad(py, nx);
    appendOutlineQuad(nx, ny);
    appendOutlineQuad(ny, px);

    appendOutlineQuad(px, pz);
    appendOutlineQuad(pz, nx);
    appendOutlineQuad(nx, nz);
    appendOutlineQuad(nz, px);

    appendOutlineQuad(py, pz);
    appendOutlineQuad(pz, ny);
    appendOutlineQuad(ny, nz);
    appendOutlineQuad(nz, py);

    vertexCount = static_cast<uint32_t>(cachedVertices.size());
}

void RigidBodyAssetRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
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
        if (!view || !view->isType<RigidBodyAsset>())
        {
            return;
        }
        uploadedWorldTransform = view->get<RigidBodyAsset>().getWorldTransform();
        lastTransformStateRev  = currentStateRev;
    }

    bool               isSelected = assetSnapshot.isSelected();
    glm::vec3          color      = isSelected ? glm::vec3(1.0f, 0.58f, 0.08f) : glm::vec3(0.92f, 0.52f, 0.24f);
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
