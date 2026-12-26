#include "Rendering/Asset/TriangulationAssetRenderer.h"

#include "Animation/AnimationResource.h"
#include "Animation/SkeletonAsset.h"
#include "Animation/Skinning/TriangulationSkinningResource.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Simulation/Animation/Skeleton/SkeletonPose.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Geometry/Triangulation/Attributes/UVResource.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Rendering/Overlay/SkeletonOverlayRenderer.h"
#include "Rendering/Renderer.h"
#include "Rendering/Triangulation/DefaultSurfaceModule.h"
#include "Rendering/Triangulation/IndexedFaceColorModule.h"
#include "Rendering/Triangulation/TexturedSurfaceModule.h"
#include "Rendering/Triangulation/TriangulationSurfaceModule.h"
#include "Resources/Material/MaterialResource.h"
#include "Resources/Texture/TextureResource.h"
#include "Workspace/Preferences/RenderPreferences.h"
#include "Workspace/Selection/SelectionEntry.h"
#include "Selection/SelectionMask_frag.h"
#include "Triangulation/Triangulation_vert.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicPipeline.h"
#include "Vulcant/Interface/Graphic/VulcantRasterizationConfig.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantShader.h"

TriangulationAssetRenderer::TriangulationAssetRenderer()
{
    surfaceModules.push_back(std::make_unique<DefaultSurfaceModule>());
    surfaceModules.push_back(std::make_unique<IndexedFaceColorModule>());
    surfaceModules.push_back(std::make_unique<TexturedSurfaceModule>());
}

TriangulationAssetRenderer::~TriangulationAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    skeletonOverlayRenderer.reset();
    selectionMaskDescriptorSet.reset();
    selectionMaskPipeline.reset();
    selectionMaskFragShader.reset();
    descriptorSets.clear();
    pipelines.clear();
    fragShaders.clear();
    vertShader.reset();
    surfaceModules.clear();
}

void TriangulationAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    lastModuleStateRev    = std::numeric_limits<size_t>::max();
    lastActiveModule      = nullptr;
    dirty                 = true;
}

CADacomb::GUID TriangulationAssetRenderer::resolveActiveAnimationGuid(const ProjectSnapshot& projectSnapshot) const
{
    if (assetId.isEmpty())
    {
        return CADacomb::GUID();
    }

    std::optional<AssetSnapshot> skinningSnap = projectSnapshot.findLinkedAsset(assetId, "Skinning");
    if (!skinningSnap.has_value())
    {
        return CADacomb::GUID();
    }

    std::optional<AssetSnapshot> skeletonSnap = projectSnapshot.findLinkedAsset(skinningSnap->getId(), "Skeleton");
    if (!skeletonSnap.has_value())
    {
        return CADacomb::GUID();
    }

    for (const AssetSnapshot& animSnap : projectSnapshot.findLinkedAssets(skeletonSnap->getId(), "Animation"))
    {
        if (animSnap.isVisible())
        {
            return animSnap.getId();
        }
    }

    return CADacomb::GUID();
}

void TriangulationAssetRenderer::rebuildVerticesAtTime(const TriangulationAsset&            triAsset,
                                                       const TriangulationSkinningResource* skinningResource,
                                                       const SkeletonAsset*                 skeletonAsset,
                                                       const AnimationResource*             selectedAnimation,
                                                       double                               animationTime,
                                                       const TriangleSubObjectSelection*    triangleSelection)
{
    cachedVertices.clear();
    if (triAsset.getTriangulation().indices.empty())
    {
        vertexCount = 0;
        return;
    }

    const auto&                    triangulation   = triAsset.getTriangulation();
    const std::vector<glm::dvec3>* vertexPositions = &triangulation.vertices;
    std::vector<glm::dvec3>        skinnedPositions;

    if (selectedAnimation && skinningResource && skeletonAsset)
    {
        const auto& skeleton     = skeletonAsset->getSkeleton();
        const auto& skinning     = skinningResource->getSkinning();
        const auto& clip         = selectedAnimation->getClip();
        auto        pose         = clip.evaluate(skeleton, animationTime, selectedAnimation->isLooping());
        auto        skinMatrices = pose.computeSkinningMatrices(skeleton);
        skinnedPositions         = skinning.computeSkinnedPositions(triangulation.vertices, skinMatrices);
        vertexPositions          = &skinnedPositions;
    }

    glm::vec3 highlightColor = glm::mix(lastColor, glm::vec3(1.0f, 0.55f, 0.05f), 0.78f);
    cachedVertices.reserve(triangulation.indices.size());

    for (size_t i = 0; i + 2 < triangulation.indices.size(); i += 3)
    {
        size_t idx0 = triangulation.indices[i];
        size_t idx1 = triangulation.indices[i + 1];
        size_t idx2 = triangulation.indices[i + 2];

        if (idx0 >= vertexPositions->size() || idx1 >= vertexPositions->size() || idx2 >= vertexPositions->size())
        {
            continue;
        }

        glm::vec3 p0 = glm::vec3((*vertexPositions)[idx0]);
        glm::vec3 p1 = glm::vec3((*vertexPositions)[idx1]);
        glm::vec3 p2 = glm::vec3((*vertexPositions)[idx2]);

        glm::vec3 normal = glm::cross(p1 - p0, p2 - p0);
        float     len    = glm::length(normal);
        if (len > 1e-6f)
        {
            normal /= len;
        }
        else
        {
            normal = glm::vec3(0.0f, 1.0f, 0.0f);
        }

        size_t    triIndex    = i / 3;
        glm::vec3 renderColor = (triangleSelection && triangleSelection->contains(triIndex)) ? highlightColor : lastColor;

        cachedVertices.push_back({ p0, normal, renderColor });
        cachedVertices.push_back({ p1, normal, renderColor });
        cachedVertices.push_back({ p2, normal, renderColor });
    }

    vertexCount = static_cast<uint32_t>(cachedVertices.size());
}

void TriangulationAssetRenderer::initializeResources(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    sceneDataUbo                   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    meshParamsUbo                  = device.createUniform(1, sizeof(AssetMeshParams));
    indirectBuffer                 = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);

    auto vertSpirv = std::vector<uint32_t>(Triangulation_vert_spirv, Triangulation_vert_spirv + Triangulation_vert_spirv_sizeInBytes / sizeof(uint32_t));
    vertShader     = device.createShader(vertSpirv);
    drawCmd        = device.createGraphicCommand();
}

void TriangulationAssetRenderer::invalidatePipelines()
{
    descriptorSets.clear();
    pipelines.clear();
    lastSet1Resources.clear();
    selectionMaskDescriptorSet.reset();
    selectionMaskPipeline.reset();
    lastMaskImage = nullptr;
}

void TriangulationAssetRenderer::ensureSelectionMaskPipeline(Renderer& renderer, Vulcant::VulcantImage& maskImage)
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

void TriangulationAssetRenderer::ensureModulePipeline(Renderer& renderer, TriangulationSurfaceModule& module)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    std::string             key    = module.getModuleKey();

    if (fragShaders.find(key) == fragShaders.end())
    {
        fragShaders[key] = device.createShader(module.getFragmentSpirv());
    }

    if (pipelines.find(key) == pipelines.end())
    {
        std::vector<Vulcant::VulcantShader*> shaders          = { fragShaders[key].get(), vertShader.get() };
        std::vector<Vulcant::VulcantImage*>  colorAttachments = { &renderer.getColor(), &renderer.getNormal() };

        Vulcant::VulcantRasterizationConfig rasterConfig;
        rasterConfig.setCullMode(lastCullMode);
        rasterConfig.setClear(false);

        pipelines[key] = device.createVulcanGraphicPipeline(shaders, colorAttachments, &renderer.getDepth(), nullptr, rasterConfig);
    }

    std::vector<std::shared_ptr<Vulcant::VulcantResource>> set1Shared = module.getSet1Resources();
    std::vector<Vulcant::VulcantResource*>                 set1Raw;
    set1Raw.reserve(set1Shared.size());
    for (const auto& res : set1Shared)
    {
        set1Raw.push_back(res.get());
    }

    if (descriptorSets.find(key) == descriptorSets.end() || lastSet1Resources[key] != set1Raw)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), meshParamsUbo->asResource() });
        if (!set1Shared.empty())
        {
            sets.push_back(set1Shared);
        }

        descriptorSets[key]    = device.createSet(sets, *fragShaders[key]);
        lastSet1Resources[key] = std::move(set1Raw);
    }
}

TriangulationSurfaceModule* TriangulationAssetRenderer::resolveAndUpdateActiveModule(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot)
{
    size_t currentStateRev = projectSnapshot.getStateRevision();
    if (lastActiveModule && currentStateRev == lastModuleStateRev)
    {
        return lastActiveModule;
    }

    lastModuleStateRev = currentStateRev;

    std::unique_ptr<BulkViewRAII> assetView = assetSnapshot.getBulkView();
    if (!assetView || !assetView->isType<TriangulationAsset>())
    {
        lastActiveModule = surfaceModules.front().get();
        return lastActiveModule;
    }
    const TriangulationAsset& triAsset = assetView->get<TriangulationAsset>();

    std::optional<AssetSnapshot> faceValuesSnap = projectSnapshot.findLinkedAsset(assetId, "FaceValues");
    if (faceValuesSnap.has_value() && faceValuesSnap->isVisible())
    {
        std::unique_ptr<BulkViewRAII> faceValuesView = faceValuesSnap->getBulkView();
        if (faceValuesView && faceValuesView->isType<FaceValuesResource>())
        {
            const FaceValuesResource& faceValues = faceValuesView->get<FaceValuesResource>();
            for (const auto& module : surfaceModules)
            {
                if (module->isCompatible(faceValues.getType()))
                {
                    module->update(renderer.getDevice(), triAsset, &faceValues);
                    lastActiveModule = module.get();
                    return lastActiveModule;
                }
            }
        }
    }

    std::optional<AssetSnapshot> uvSnap  = projectSnapshot.findLinkedAsset(assetId, "UV");
    std::optional<AssetSnapshot> texSnap = projectSnapshot.findLinkedAsset(assetId, "Texture");
    if (uvSnap.has_value() && uvSnap->isVisible() && texSnap.has_value() && texSnap->isVisible())
    {
        std::unique_ptr<BulkViewRAII> uvView  = uvSnap->getBulkView();
        std::unique_ptr<BulkViewRAII> texView = texSnap->getBulkView();
        if (uvView && uvView->isType<UVResource>() && texView && texView->isType<TextureResource>())
        {
            const UVResource&      uvRes  = uvView->get<UVResource>();
            const TextureResource& texRes = texView->get<TextureResource>();
            if (uvRes.getUVs().getCornerCount() > 0 && !texRes.getTexture().isEmpty())
            {
                for (const auto& module : surfaceModules)
                {
                    auto* texturedModule = dynamic_cast<TexturedSurfaceModule*>(module.get());
                    if (texturedModule)
                    {
                        texturedModule->updateTextured(renderer.getDevice(), triAsset, uvRes, texRes);
                        lastActiveModule = texturedModule;
                        return lastActiveModule;
                    }
                }
            }
        }
    }

    surfaceModules.front()->update(renderer.getDevice(), triAsset, nullptr);
    lastActiveModule = surfaceModules.front().get();
    return lastActiveModule;
}

void TriangulationAssetRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    if (!vertShader)
    {
        initializeResources(renderer);
        dirty = true;
    }

    const RenderPreferences& renderPreferences = projectSnapshot.getPreferences().getRenderPreferences();

    const Vulcant::VulcantImage* targetColor = &renderer.getColor();
    glm::ivec2                   targetRes   = targetColor->getResolution();
    if (targetRes.x <= 0 || targetRes.y <= 0)
    {
        return;
    }

    Vulcant::VulcantCullMode targetCullMode = static_cast<Vulcant::VulcantCullMode>(renderPreferences.getCullMode());
    if (targetRes != lastResolution || targetColor != lastColorImage || targetCullMode != lastCullMode)
    {
        lastResolution = targetRes;
        lastColorImage = targetColor;
        lastCullMode   = targetCullMode;
        invalidatePipelines();
        drawCmd = renderer.getDevice().createGraphicCommand();
    }

    size_t         currentStateRev          = projectSnapshot.getStateRevision();
    size_t         currentSelectionRevision = projectSnapshot.getSelectionRevision();
    CADacomb::GUID activeAnimGuid           = resolveActiveAnimationGuid(projectSnapshot);
    bool           hasActiveAnimation       = !activeAnimGuid.isEmpty();
    double         currentTime              = hasActiveAnimation ? projectSnapshot.getCurrentTime() : 0.0;
    bool           animationChanged         = (activeAnimGuid != lastAnimationGuid) || (hasActiveAnimation && currentTime != lastAnimationTime);
    bool           needsRebuild             = dirty || assetSnapshot.getRevision() != lastRevision || currentSelectionRevision != lastSelectionRevision || animationChanged || !vertexBuffer;
    bool           needsTransform           = currentStateRev != lastTransformStateRev;

    if (needsRebuild || needsTransform)
    {
        glm::vec3 resolvedColor(0.75f, 0.78f, 0.82f);
        if (std::optional<AssetSnapshot> materialSnap = projectSnapshot.findLinkedAsset(assetId, "Material"); materialSnap.has_value())
        {
            std::unique_ptr<BulkViewRAII> materialView = materialSnap->getBulkView();
            if (materialView && materialView->isType<MaterialResource>())
            {
                resolvedColor = materialView->get<MaterialResource>().getColor();
            }
        }

        std::unique_ptr<BulkViewRAII> assetView = assetSnapshot.getBulkView();
        if (!assetView || !assetView->isType<TriangulationAsset>())
        {
            return;
        }
        const TriangulationAsset& triAsset = assetView->get<TriangulationAsset>();
        uploadedWorldTransform             = triAsset.getWorldTransform();
        lastTransformStateRev              = currentStateRev;

        if (needsRebuild || lastColor != resolvedColor)
        {
            lastColor             = resolvedColor;
            lastSelectionRevision = currentSelectionRevision;
            lastAnimationGuid     = activeAnimGuid;
            lastAnimationTime     = currentTime;

            std::unique_ptr<BulkViewRAII> skinningView;
            std::unique_ptr<BulkViewRAII> skeletonView;
            std::unique_ptr<BulkViewRAII> animationView;

            const TriangulationSkinningResource* skinningPtr = nullptr;
            const SkeletonAsset*                 skeletonPtr = nullptr;
            const AnimationResource*             animPtr     = nullptr;

            std::optional<AssetSnapshot> skinningSnap = projectSnapshot.findLinkedAsset(assetId, "Skinning");
            if (skinningSnap.has_value())
            {
                skinningView = skinningSnap->getBulkView();
                if (skinningView && skinningView->isType<TriangulationSkinningResource>())
                {
                    skinningPtr = &skinningView->get<TriangulationSkinningResource>();
                }
                std::optional<AssetSnapshot> skeletonSnap = projectSnapshot.findLinkedAsset(skinningSnap->getId(), "Skeleton");
                if (skeletonSnap.has_value())
                {
                    skeletonView = skeletonSnap->getBulkView();
                    if (skeletonView && skeletonView->isType<SkeletonAsset>())
                    {
                        skeletonPtr = &skeletonView->get<SkeletonAsset>();
                    }
                }
            }

            if (hasActiveAnimation)
            {
                std::optional<AssetSnapshot> animSnap = projectSnapshot.findAsset(activeAnimGuid);
                if (animSnap.has_value())
                {
                    animationView = animSnap->getBulkView();
                    if (animationView && animationView->isType<AnimationResource>())
                    {
                        animPtr = &animationView->get<AnimationResource>();
                    }
                }
            }

            std::unique_ptr<SelectionViewRAII> selectionView     = assetSnapshot.getSelectionView();
            const TriangleSubObjectSelection*  triangleSelection = nullptr;
            if (selectionView)
            {
                for (const auto& subObj : selectionView->get().getSubObjects())
                {
                    if (auto triSub = dynamic_cast<const TriangleSubObjectSelection*>(subObj.get()))
                    {
                        triangleSelection = triSub;
                        break;
                    }
                }
            }

            rebuildVerticesAtTime(triAsset, skinningPtr, skeletonPtr, animPtr, currentTime, triangleSelection);
            if (vertexCount > 0)
            {
                if (drawCmd)
                {
                    drawCmd->wait();
                }
                if (!vertexBuffer || vertexCount > vertexBufferCapacity)
                {
                    vertexBufferCapacity = vertexCount;
                    vertexBuffer         = renderer.getDevice().createVertexBuffer(vertexBufferCapacity, sizeof(Vulcant::Toolkit::MeshVertex), false);
                }
                vertexBuffer->uploadToGPU(cachedVertices.data(), vertexCount, 0);
                uint32_t indirectCmd[4] = { vertexCount, 1u, 0u, 0u };
                indirectBuffer->uploadToGPU(indirectCmd, 1);
            }
            else
            {
                vertexBuffer.reset();
                vertexBufferCapacity = 0;
            }
            dirty        = false;
            lastRevision = assetSnapshot.getRevision();
        }
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);

    meshParams.params.wireframeColor = glm::vec4(renderPreferences.getWireframeColor(), 1.5f);
    meshParams.params.wireframeMode  = renderPreferences.getWireframeMode();
    meshParams.setTransformation(uploadedWorldTransform);
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    if (vertexCount == 0 || !vertexBuffer || !drawCmd)
    {
        return;
    }

    TriangulationSurfaceModule* activeModule = resolveAndUpdateActiveModule(renderer, assetSnapshot, projectSnapshot);
    if (auto* texturedModule = dynamic_cast<TexturedSurfaceModule*>(activeModule))
    {
        if (texturedModule->consumeResourcesChanged())
        {
            if (drawCmd)
            {
                drawCmd->wait();
            }
            descriptorSets.erase(texturedModule->getModuleKey());
        }
    }
    ensureModulePipeline(renderer, *activeModule);

    std::string key = activeModule->getModuleKey();
    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*pipelines[key]);
    drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
    drawCmd->drawIndirect(*indirectBuffer, descriptorSets[key].get(), vertexBuffer.get());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();

    renderSkeletonOverlay(renderer, projectSnapshot, sceneData, activeAnimGuid, currentTime);
}

void TriangulationAssetRenderer::renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty() || vertexCount == 0 || !vertexBuffer || !drawCmd || !vertShader)
    {
        return;
    }

    glm::ivec2 targetRes = maskImage.getResolution();
    if (targetRes.x <= 0 || targetRes.y <= 0)
    {
        return;
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);
    meshParams.setTransformation(uploadedWorldTransform);
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    ensureSelectionMaskPipeline(renderer, maskImage);

    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*selectionMaskPipeline);
    drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
    drawCmd->drawIndirect(*indirectBuffer, selectionMaskDescriptorSet.get(), vertexBuffer.get());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}

void TriangulationAssetRenderer::renderSkeletonOverlay(Renderer&                          renderer,
                                                       const ProjectSnapshot&             projectSnapshot,
                                                       const Vulcant::Toolkit::SceneData& sceneData,
                                                       const CADacomb::GUID&              activeAnimGuid,
                                                       double                             currentTime)
{
    std::optional<AssetSnapshot> skinningSnap = projectSnapshot.findLinkedAsset(assetId, "Skinning");
    if (!skinningSnap.has_value())
    {
        return;
    }

    std::optional<AssetSnapshot> skeletonSnap = projectSnapshot.findLinkedAsset(skinningSnap->getId(), "Skeleton");
    if (!skeletonSnap.has_value() || !skeletonSnap->isVisible())
    {
        return;
    }

    std::unique_ptr<BulkViewRAII> skeletonView = skeletonSnap->getBulkView();
    if (!skeletonView || !skeletonView->isType<SkeletonAsset>())
    {
        return;
    }

    const auto& skeleton = skeletonView->get<SkeletonAsset>().getSkeleton();
    auto        pose     = skeleton.createRestPose();

    if (!activeAnimGuid.isEmpty())
    {
        std::optional<AssetSnapshot> animSnap = projectSnapshot.findAsset(activeAnimGuid);
        if (animSnap.has_value())
        {
            std::unique_ptr<BulkViewRAII> animView = animSnap->getBulkView();
            if (animView && animView->isType<AnimationResource>())
            {
                const AnimationResource& anim = animView->get<AnimationResource>();
                pose                          = anim.getClip().evaluate(skeleton, currentTime, anim.isLooping());
            }
        }
    }

    if (!skeletonOverlayRenderer)
    {
        skeletonOverlayRenderer = std::make_unique<SkeletonOverlayRenderer>();
    }

    auto modelMatrices = pose.computeModelMatrices(skeleton);
    skeletonOverlayRenderer->render(renderer, sceneData, uploadedWorldTransform, skeleton, modelMatrices);
}
