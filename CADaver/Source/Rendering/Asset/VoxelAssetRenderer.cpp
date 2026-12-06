#include "VoxelAssetRenderer.h"

#include "Database/Asset/Geometry/VoxelAsset.h"
#include "Database/Preferences/RenderPreferences.h"
#include "Database/Preferences/SVOPreferences.h"
#include "Database/Selection/Selection.h"
#include "Database/Selection/SelectionEntry.h"
#include "Database/Selection/VoxelSubObjectSelection.h"
#include "Execution/GatedDatabase.h"
#include "Rendering/Renderer.h"
#include "Selection/SelectionHighlight_vert.h"
#include "Selection/SelectionMask_frag.h"
#include "Triangulation/Triangulation_Default_frag.h"
#include "Triangulation/Triangulation_vert.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicPipeline.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Graphic/VulcantRasterizationConfig.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantShader.h"

#include <algorithm>
#include <cstdint>
#include <vector>

VoxelAssetRenderer::VoxelAssetRenderer() {}

VoxelAssetRenderer::VoxelAssetRenderer(std::shared_ptr<const VoxelAsset> assetInput)
  : asset(std::move(assetInput))
{
}

VoxelAssetRenderer::~VoxelAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    raycastRenderer.reset();
    selectionRaycastRenderer.reset();
    tetraRaycastRenderer.reset();
    selectionLodMesh.reset();
    activeSelectionOwner.reset();
    lodMesh.reset();
    selectionMaskDescriptorSet.reset();
    selectionMaskPipeline.reset();
    selectionMaskFragShader.reset();
    highlightPipeline.reset();
    highlightVertShader.reset();
    descriptorSet.reset();
    pipeline.reset();
    fragShader.reset();
    vertShader.reset();
}

void VoxelAssetRenderer::setAsset(const std::shared_ptr<const Asset>& newAsset)
{
    asset = std::dynamic_pointer_cast<const VoxelAsset>(newAsset);
    dirty = true;
}

void VoxelAssetRenderer::rebuildMesh(Renderer& renderer, int chunkSize, int vertexCapacity)
{
    if (!asset)
    {
        lodMesh.reset();
        dirty = false;
        return;
    }

    lastChunkSize      = chunkSize;
    lastVertexCapacity = vertexCapacity;

    lodMesh =
      std::make_unique<CADacomb::Render::SVOLODMesh<bool>>(renderer.getDevice(), asset->getSVO(), asset->getAABB(), static_cast<size_t>(lastVertexCapacity), static_cast<uint32_t>(lastChunkSize));

    dirty        = false;
    lastRevision = asset->getRevision();
}

void VoxelAssetRenderer::initializeResources(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    sceneDataUbo                   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    meshParamsUbo                  = device.createUniform(1, sizeof(AssetMeshParams));
    indirectBuffer                 = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);

    auto vertSpirv          = std::vector<uint32_t>(Triangulation_vert_spirv, Triangulation_vert_spirv + Triangulation_vert_spirv_sizeInBytes / sizeof(uint32_t));
    auto highlightVertSpirv = std::vector<uint32_t>(SelectionHighlight_vert_spirv, SelectionHighlight_vert_spirv + SelectionHighlight_vert_spirv_sizeInBytes / sizeof(uint32_t));
    auto fragSpirv          = std::vector<uint32_t>(Triangulation_Default_frag_spirv, Triangulation_Default_frag_spirv + Triangulation_Default_frag_spirv_sizeInBytes / sizeof(uint32_t));
    vertShader              = device.createShader(vertSpirv);
    highlightVertShader     = device.createShader(highlightVertSpirv);
    fragShader              = device.createShader(fragSpirv);
    drawCmd                 = device.createGraphicCommand();
}

void VoxelAssetRenderer::invalidatePipeline()
{
    descriptorSet.reset();
    pipeline.reset();
    highlightPipeline.reset();
    selectionMaskDescriptorSet.reset();
    selectionMaskPipeline.reset();
    lastMaskImage = nullptr;
}

void VoxelAssetRenderer::ensurePipeline(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();

    if (!pipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders          = { fragShader.get(), vertShader.get() };
        std::vector<Vulcant::VulcantImage*>  colorAttachments = { &renderer.getColor(), &renderer.getNormal() };

        Vulcant::VulcantRasterizationConfig rasterConfig;
        rasterConfig.setCullMode(lastCullMode);
        rasterConfig.setClear(false);

        pipeline = device.createVulcanGraphicPipeline(shaders, colorAttachments, &renderer.getDepth(), nullptr, rasterConfig);
    }

    if (!descriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), meshParamsUbo->asResource() });
        descriptorSet = device.createSet(sets, *fragShader);
    }
}

void VoxelAssetRenderer::ensureSelectionHighlightPipeline(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();

    if (!highlightPipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders          = { fragShader.get(), highlightVertShader.get() };
        std::vector<Vulcant::VulcantImage*>  colorAttachments = { &renderer.getColor(), &renderer.getNormal() };

        Vulcant::VulcantRasterizationConfig rasterConfig;
        rasterConfig.setCullMode(lastCullMode);
        rasterConfig.setClear(false);

        highlightPipeline = device.createVulcanGraphicPipeline(shaders, colorAttachments, &renderer.getDepth(), nullptr, rasterConfig);
    }

    if (!descriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), meshParamsUbo->asResource() });
        descriptorSet = device.createSet(sets, *fragShader);
    }
}

void VoxelAssetRenderer::ensureSelectionMaskPipeline(Renderer& renderer, Vulcant::VulcantImage& maskImage)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();

    if (!selectionMaskFragShader)
    {
        auto maskFragSpirv      = std::vector<uint32_t>(SelectionMask_frag_spirv, SelectionMask_frag_spirv + SelectionMask_frag_spirv_sizeInBytes / sizeof(uint32_t));
        selectionMaskFragShader = device.createShader(maskFragSpirv);
    }

    if (lastMaskImage != &maskImage)
    {
        selectionMaskPipeline.reset();
        selectionMaskDescriptorSet.reset();
        lastMaskImage = &maskImage;
    }

    if (!selectionMaskPipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders          = { selectionMaskFragShader.get(), vertShader.get() };
        std::vector<Vulcant::VulcantImage*>  colorAttachments = { &maskImage };

        Vulcant::VulcantRasterizationConfig rasterConfig;
        rasterConfig.setCullMode(lastCullMode);
        rasterConfig.setClear(false);

        selectionMaskPipeline = device.createVulcanGraphicPipeline(shaders, colorAttachments, nullptr, nullptr, rasterConfig);
    }

    if (!selectionMaskDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), meshParamsUbo->asResource() });
        selectionMaskDescriptorSet = device.createSet(sets, *selectionMaskFragShader);
    }
}

void VoxelAssetRenderer::updateSelectionMesh(Renderer& renderer, int chunkSize, int vertexCapacity)
{
    const Selection& selection                = renderer.getSelection();
    size_t           currentSelectionRevision = selection.getRevision();

    if (currentSelectionRevision == lastSelectionRevision && !dirty)
    {
        return;
    }

    lastSelectionRevision     = currentSelectionRevision;
    selectionLodReady         = false;
    selectionStableFrameCount = 0;
    lastSelectionVertexCount  = 0;
    lastSelectionChunkCount   = 0;
    selectionLodMesh.reset();
    activeSelectionOwner.reset();

    const SelectionEntry* entry = selection.findEntry(asset->getId());
    if (!entry)
    {
        return;
    }

    for (const auto& subObj : entry->getSubObjects())
    {
        auto voxelSub = std::dynamic_pointer_cast<const VoxelSubObjectSelection>(subObj);
        if (voxelSub && !voxelSub->isEmpty())
        {
            activeSelectionOwner = voxelSub;
            size_t cap           = static_cast<size_t>(std::max(vertexCapacity / 2, 250000));
            selectionLodMesh     = std::make_unique<CADacomb::Render::SVOLODMesh<bool>>(renderer.getDevice(), voxelSub->getSVO(), asset->getAABB(), cap, static_cast<uint32_t>(chunkSize));
            selectionLodMesh->setColor(glm::vec3(1.0f, 0.55f, 0.05f));
            break;
        }
    }
}

void VoxelAssetRenderer::updateSelectionRaycast(Renderer& renderer)
{
    const Selection& selection                = renderer.getSelection();
    size_t           currentSelectionRevision = selection.getRevision();

    if (currentSelectionRevision == lastSelectionRevision && !dirty)
    {
        return;
    }

    lastSelectionRevision   = currentSelectionRevision;
    hasSelectionRaycastData = false;

    const SelectionEntry* entry = selection.findEntry(asset->getId());
    if (!entry)
    {
        return;
    }

    for (const auto& subObj : entry->getSubObjects())
    {
        auto voxelSub = std::dynamic_pointer_cast<const VoxelSubObjectSelection>(subObj);
        if (voxelSub && !voxelSub->isEmpty())
        {
            if (!selectionRaycastRenderer)
            {
                selectionRaycastRenderer = std::make_unique<CADacomb::Render::SVORaycastRenderer>(renderer.getDevice());
            }
            selectionRaycastRenderer->uploadSVO(voxelSub->getSVO());
            hasSelectionRaycastData = true;
            break;
        }
    }
}

void VoxelAssetRenderer::renderSelectionHighlight(Renderer&                          renderer,
                                                  const Vulcant::Toolkit::SceneData& worldSceneData,
                                                  const Vulcant::Toolkit::SceneData& localSceneData,
                                                  CADacomb::LODStrategy&             activeStrategy)
{
    if (!selectionLodMesh || !drawCmd)
    {
        return;
    }

    glm::ivec2 targetRes = renderer.getColor().getResolution();
    if (targetRes.x <= 0 || targetRes.y <= 0)
    {
        return;
    }

    selectionLodMesh->update(localSceneData, activeStrategy);
    uint32_t selVertexCount = static_cast<uint32_t>(selectionLodMesh->getVertexCount());

    if (!selectionLodReady)
    {
        const auto& selChunks = selectionLodMesh->getChunks();
        bool        anyDirty  = false;
        int         selMaxLod = 0;
        for (const auto& chunk : selChunks)
        {
            if (chunk.isDirty())
            {
                anyDirty = true;
                break;
            }
            selMaxLod = std::max(selMaxLod, chunk.getLOD());
        }

        bool coarserThanMain = false;
        if (lodMesh && !lodMesh->getChunks().empty())
        {
            int mainMaxLod = 0;
            for (const auto& chunk : lodMesh->getChunks())
            {
                mainMaxLod = std::max(mainMaxLod, chunk.getLOD());
            }
            coarserThanMain = (selMaxLod > mainMaxLod);
        }

        if (!anyDirty && !coarserThanMain && selVertexCount > 0 && selVertexCount == lastSelectionVertexCount && selChunks.size() == lastSelectionChunkCount)
        {
            selectionStableFrameCount++;
            if (selectionStableFrameCount >= 2)
            {
                selectionLodReady = true;
            }
        }
        else
        {
            selectionStableFrameCount = 0;
        }

        lastSelectionVertexCount = selVertexCount;
        lastSelectionChunkCount  = selChunks.size();

        if (!selectionLodReady)
        {
            return;
        }
    }

    if (selVertexCount == 0)
    {
        return;
    }

    sceneDataUbo->uploadToGPU(&worldSceneData, 1);
    meshParams.setTransformation(asset->getWorldTransform());
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    ensureSelectionHighlightPipeline(renderer);
    uint32_t indirectCmd[4] = { selVertexCount, 1u, 0u, 0u };
    indirectBuffer->uploadToGPU(indirectCmd, 1);

    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*highlightPipeline);
    drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
    drawCmd->drawIndirect(*indirectBuffer, descriptorSet.get(), &selectionLodMesh->getVertexBuffer());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}

void VoxelAssetRenderer::render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& worldSceneData)
{
    if (!asset)
    {
        return;
    }

    Polyglot::Node svoPrefRes = gatedDatabase.execute({
      {    "type", "GetSVOPreferences" },
      { "version",                   1 }
    });
    SVOPreferences svoPrefs;
    if (svoPrefRes.contains("preferences"))
    {
        svoPrefs.fromNode(svoPrefRes["preferences"]);
    }

    int renderMode = svoPrefs.getRenderMode();
    if (renderMode != lastRenderMode)
    {
        lastRenderMode = renderMode;
        dirty          = true;
        if (renderMode != 0)
        {
            lodMesh.reset();
            selectionLodMesh.reset();
            activeSelectionOwner.reset();
            selectionLodReady = false;
        }
        if (renderMode != 1)
        {
            raycastRenderer.reset();
            selectionRaycastRenderer.reset();
            hasSelectionRaycastData = false;
        }
        if (renderMode != 2)
        {
            tetraRaycastRenderer.reset();
        }
    }

    if (!vertShader)
    {
        initializeResources(renderer);
        dirty = true;
    }

    Polyglot::Node    renderPrefRes = gatedDatabase.execute({
      {    "type", "GetRenderPreferences" },
      { "version",                      1 }
    });
    RenderPreferences renderPreferences;
    if (renderPrefRes.contains("preferences"))
    {
        renderPreferences.fromNode(renderPrefRes["preferences"]);
    }

    glm::ivec2               targetRes      = renderer.getColor().getResolution();
    Vulcant::VulcantCullMode targetCullMode = static_cast<Vulcant::VulcantCullMode>(renderPreferences.getCullMode());
    if (targetRes != lastResolution || targetCullMode != lastCullMode)
    {
        lastResolution = targetRes;
        lastCullMode   = targetCullMode;
        invalidatePipeline();
        if (targetRes.x > 0 && targetRes.y > 0)
        {
            drawCmd = renderer.getDevice().createGraphicCommand();
        }
    }

    glm::mat4                   model          = glm::mat4(asset->getWorldTransform());
    Vulcant::Toolkit::SceneData localSceneData = worldSceneData;
    localSceneData.viewMatrix                  = worldSceneData.viewMatrix * model;
    localSceneData.invViewMatrix               = glm::inverse(localSceneData.viewMatrix);
    localSceneData.cameraPos                   = glm::vec4(glm::vec3(localSceneData.invViewMatrix[3]), 1.0f);

    int                    strategyType   = svoPrefs.getStrategyType();
    CADacomb::LODStrategy* activeStrategy = &frustumAdaptiveStrategy;

    if (strategyType == 0)
    {
        frustumAdaptiveStrategy.setMinPixelSize(svoPrefs.getMinPixelSize());
        frustumAdaptiveStrategy.setMaxPixelSize(svoPrefs.getMaxPixelSize());
        frustumAdaptiveStrategy.setTargetFillRatio(svoPrefs.getTargetFillRatio());
        frustumAdaptiveStrategy.setMaxDepth(svoPrefs.getMaxDepth());
        frustumAdaptiveStrategy.setFrustumCullingEnabled(svoPrefs.isFrustumCullingEnabled());
        activeStrategy = &frustumAdaptiveStrategy;
    }
    else if (strategyType == 1)
    {
        screenSpaceStrategy.setMinPixelSize(svoPrefs.getMinPixelSize());
        screenSpaceStrategy.setMaxPixelSize(svoPrefs.getMaxPixelSize());
        activeStrategy = &screenSpaceStrategy;
    }
    else if (strategyType == 2)
    {
        capacityStrategy.setTargetFillRatio(svoPrefs.getTargetFillRatio());
        activeStrategy = &capacityStrategy;
    }
    else if (strategyType == 3)
    {
        distanceBandStrategy.setNearDistance(svoPrefs.getNearDistance());
        distanceBandStrategy.setFarDistance(svoPrefs.getFarDistance());
        activeStrategy = &distanceBandStrategy;
    }
    else
    {
        int dec = svoPrefs.getFixedDecision();
        fixedStrategy.setDecision(dec == 0 ? CADacomb::LODDecision::Refine : (dec == 2 ? CADacomb::LODDecision::Coarsen : CADacomb::LODDecision::Keep));
        activeStrategy = &fixedStrategy;
    }

    meshParams.params.wireframeColor = glm::vec4(renderPreferences.getWireframeColor(), 1.5f);
    meshParams.params.wireframeMode  = renderPreferences.getWireframeMode();

    const glm::vec3 baseMeshColor(0.6f, 0.75f, 0.9f);

    if (renderMode == 1 || renderMode == 2)
    {
        uint32_t maxDepth = (svoPrefs.getMaxDepth() > 0) ? static_cast<uint32_t>(svoPrefs.getMaxDepth()) : 0u;

        if (renderMode == 1)
        {
            if (!raycastRenderer)
            {
                raycastRenderer = std::make_unique<CADacomb::Render::SVORaycastRenderer>(renderer.getDevice());
                dirty           = true;
            }

            updateSelectionRaycast(renderer);

            if (dirty || asset->getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter())
            {
                raycastRenderer->uploadSVO(asset->getSVO());
                dirty              = false;
                lastRevision       = asset->getRevision();
                lastRebuildCounter = svoPrefs.getRebuildCounter();
            }

            if (hasSelectionRaycastData && selectionRaycastRenderer)
            {
                selectionRaycastRenderer->render(renderer.getColor(),
                                                 renderer.getNormal(),
                                                 renderer.getDepth(),
                                                 worldSceneData,
                                                 asset->getAABB(),
                                                 asset->getWorldTransform(),
                                                 glm::vec3(1.0f, 0.55f, 0.05f),
                                                 static_cast<float>(svoPrefs.getMinPixelSize()),
                                                 maxDepth);
            }

            raycastRenderer->render(renderer.getColor(),
                                    renderer.getNormal(),
                                    renderer.getDepth(),
                                    worldSceneData,
                                    asset->getAABB(),
                                    asset->getWorldTransform(),
                                    baseMeshColor,
                                    static_cast<float>(svoPrefs.getMinPixelSize()),
                                    maxDepth);
            return;
        }

        if (!tetraRaycastRenderer)
        {
            tetraRaycastRenderer = std::make_unique<CADacomb::Render::SVOTetraRaycastRenderer>(renderer.getDevice());
            wobbleStartTime      = std::chrono::steady_clock::now();
            dirty                = true;
        }

        if (dirty || asset->getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter())
        {
            tetraRaycastRenderer->uploadSVO(asset->getSVO(), asset->getAABB(), 4u);
            dirty              = false;
            lastRevision       = asset->getRevision();
            lastRebuildCounter = svoPrefs.getRebuildCounter();
        }

        float elapsedSeconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - wobbleStartTime).count();
        tetraRaycastRenderer->deformSine(asset->getAABB(), elapsedSeconds, 0.08f);
        tetraRaycastRenderer->render(renderer.getColor(),
                                     renderer.getNormal(),
                                     renderer.getDepth(),
                                     worldSceneData,
                                     asset->getAABB(),
                                     asset->getWorldTransform(),
                                     baseMeshColor,
                                     static_cast<float>(svoPrefs.getMinPixelSize()),
                                     maxDepth);
        return;
    }

    updateSelectionMesh(renderer, svoPrefs.getChunkSize(), svoPrefs.getVertexCapacity());

    if (dirty || asset->getRevision() != lastRevision || !lodMesh || lastChunkSize != svoPrefs.getChunkSize() || lastVertexCapacity != svoPrefs.getVertexCapacity() ||
        lastRebuildCounter != svoPrefs.getRebuildCounter())
    {
        rebuildMesh(renderer, svoPrefs.getChunkSize(), svoPrefs.getVertexCapacity());
        lastRebuildCounter = svoPrefs.getRebuildCounter();
    }

    if (!lodMesh)
    {
        return;
    }

    sceneDataUbo->uploadToGPU(&worldSceneData, 1);
    meshParams.setTransformation(asset->getWorldTransform());
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    lodMesh->setColor(baseMeshColor);
    lodMesh->update(localSceneData, *activeStrategy);

    uint32_t vertexCount = static_cast<uint32_t>(lodMesh->getVertexCount());
    if (vertexCount > 0 && drawCmd)
    {
        ensurePipeline(renderer);
        uint32_t indirectCmd[4] = { vertexCount, 1u, 0u, 0u };
        indirectBuffer->uploadToGPU(indirectCmd, 1);

        drawCmd->wait();
        drawCmd->startRecord();
        drawCmd->beginRendering(*pipeline);
        drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
        drawCmd->drawIndirect(*indirectBuffer, descriptorSet.get(), &lodMesh->getVertexBuffer());
        drawCmd->endRendering();
        drawCmd->endRecord();
        drawCmd->runAsync();
        drawCmd->wait();
    }

    renderSelectionHighlight(renderer, worldSceneData, localSceneData, *activeStrategy);
}

void VoxelAssetRenderer::renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!asset || !lodMesh || !drawCmd || !vertShader)
    {
        return;
    }

    uint32_t vertexCount = static_cast<uint32_t>(lodMesh->getVertexCount());
    if (vertexCount == 0)
    {
        return;
    }

    glm::ivec2 targetRes = maskImage.getResolution();
    if (targetRes.x <= 0 || targetRes.y <= 0)
    {
        return;
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);
    meshParams.setTransformation(asset->getWorldTransform());
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    ensureSelectionMaskPipeline(renderer, maskImage);
    uint32_t indirectCmd[4] = { vertexCount, 1u, 0u, 0u };
    indirectBuffer->uploadToGPU(indirectCmd, 1);

    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*selectionMaskPipeline);
    drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
    drawCmd->drawIndirect(*indirectBuffer, selectionMaskDescriptorSet.get(), &lodMesh->getVertexBuffer());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}
