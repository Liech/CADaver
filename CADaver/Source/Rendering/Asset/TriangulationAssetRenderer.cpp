#include "Rendering/Asset/TriangulationAssetRenderer.h"

#include "Animation/AnimationResource.h"
#include "Animation/SkeletonAsset.h"
#include "Animation/Skinning/TriangulationSkinningResource.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Simulation/Animation/Skeleton/SkeletonPose.h"
#include "CADaverClient/Workspace/Preferences/Preferences.h"
#include "CADaverClient/Workspace/Preferences/RenderPreferences.h"
#include "CADaverClient/Workspace/Selection/Selection.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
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
#include "Workspace/Selection/SelectionEntry.h"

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

CADacomb::GUID TriangulationAssetRenderer::resolveActiveAnimationGuid(const ProjectReadView& readView) const
{
    if (assetId.isEmpty())
    {
        return CADacomb::GUID();
    }

    const Project&               project      = readView.getProject();
    std::shared_ptr<const Asset> skinningLink = project.getLinkedAsset(assetId, "Skinning");
    if (!skinningLink)
    {
        return CADacomb::GUID();
    }

    std::shared_ptr<const Asset> skeletonLink = project.getLinkedAsset(skinningLink->getId(), "Skeleton");
    if (!skeletonLink)
    {
        return CADacomb::GUID();
    }

    for (const std::shared_ptr<const Asset>& animLink : project.getLinkedAssets(skeletonLink->getId(), "Animation"))
    {
        if (animLink && animLink->getVisible())
        {
            return animLink->getId();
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

TriangulationSurfaceModule* TriangulationAssetRenderer::resolveAndUpdateActiveModule(Renderer& renderer, const ProjectReadView& readView)
{
    size_t currentStateRev = readView.getStateRevision();
    if (lastActiveModule && currentStateRev == lastModuleStateRev)
    {
        return lastActiveModule;
    }

    const auto* triAsset = dynamic_cast<const TriangulationAsset*>(readView.tryGetAsset(assetId));
    if (!triAsset)
    {
        return lastActiveModule ? lastActiveModule : surfaceModules.front().get();
    }

    lastModuleStateRev     = currentStateRev;
    const Project& project = readView.getProject();

    if (std::shared_ptr<const Asset> faceValuesLink = project.getLinkedAsset(assetId, "FaceValues"))
    {
        if (const auto* faceValues = dynamic_cast<const FaceValuesResource*>(readView.tryGetAsset(faceValuesLink->getId())); faceValues && faceValues->getVisible())
        {
            for (const auto& module : surfaceModules)
            {
                if (module->isCompatible(faceValues->getType()))
                {
                    module->update(renderer.getDevice(), *triAsset, faceValues);
                    lastActiveModule = module.get();
                    return lastActiveModule;
                }
            }
        }
    }

    std::shared_ptr<const Asset> uvLink  = project.getLinkedAsset(assetId, "UV");
    std::shared_ptr<const Asset> texLink = project.getLinkedAsset(assetId, "Texture");
    if (uvLink && texLink)
    {
        const auto* uvRes  = dynamic_cast<const UVResource*>(readView.tryGetAsset(uvLink->getId()));
        const auto* texRes = dynamic_cast<const TextureResource*>(readView.tryGetAsset(texLink->getId()));
        if (uvRes && uvRes->getVisible() && texRes && texRes->getVisible() && uvRes->getUVs().getCornerCount() > 0 && !texRes->getTexture().isEmpty())
        {
            for (const auto& module : surfaceModules)
            {
                auto* texturedModule = dynamic_cast<TexturedSurfaceModule*>(module.get());
                if (texturedModule)
                {
                    texturedModule->updateTextured(renderer.getDevice(), *triAsset, *uvRes, *texRes);
                    lastActiveModule = texturedModule;
                    return lastActiveModule;
                }
            }
        }
    }

    surfaceModules.front()->update(renderer.getDevice(), *triAsset, nullptr);
    lastActiveModule = surfaceModules.front().get();
    return lastActiveModule;
}

void TriangulationAssetRenderer::render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData)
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

    const RenderPreferences& renderPreferences = preferences.getRenderPreferences();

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

    const bool     lockedExclusive    = readView.isLockedExclusive(assetId);
    CADacomb::GUID activeAnimGuid     = lockedExclusive ? lastAnimationGuid : resolveActiveAnimationGuid(readView);
    bool           hasActiveAnimation = !activeAnimGuid.isEmpty();
    double         currentTime        = hasActiveAnimation ? readView.getCurrentTime() : 0.0;

    if (!lockedExclusive)
    {
        if (const auto* triAsset = dynamic_cast<const TriangulationAsset*>(readView.tryGetAsset(assetId)))
        {
            const Project& project = readView.getProject();
            glm::vec3      resolvedColor(0.75f, 0.78f, 0.82f);
            if (std::shared_ptr<const Asset> linkedMat = project.getLinkedAsset(assetId, "Material"))
            {
                if (const auto* material = dynamic_cast<const MaterialResource*>(readView.tryGetAsset(linkedMat->getId())))
                {
                    resolvedColor = material->getColor();
                }
            }

            size_t currentTransformRev      = readView.getTransformRevision();
            size_t currentSelectionRevision = selection.getRevision();
            bool   animationChanged         = (activeAnimGuid != lastAnimationGuid) || (hasActiveAnimation && currentTime != lastAnimationTime);
            bool   needsRebuild =
              dirty || triAsset->getRevision() != lastRevision || currentSelectionRevision != lastSelectionRevision || animationChanged || !vertexBuffer || lastColor != resolvedColor;
            bool needsTransform = currentTransformRev != lastTransformStateRev;

            if (needsRebuild || needsTransform)
            {
                uploadedWorldTransform = triAsset->getWorldTransform();
                lastTransformStateRev  = currentTransformRev;

                if (needsRebuild)
                {
                    lastColor             = resolvedColor;
                    lastSelectionRevision = currentSelectionRevision;
                    lastAnimationGuid     = activeAnimGuid;
                    lastAnimationTime     = currentTime;

                    const TriangulationSkinningResource* skinningPtr = nullptr;
                    const SkeletonAsset*                 skeletonPtr = nullptr;
                    const AnimationResource*             animPtr     = nullptr;

                    if (std::shared_ptr<const Asset> skinningLink = project.getLinkedAsset(assetId, "Skinning"))
                    {
                        skinningPtr = dynamic_cast<const TriangulationSkinningResource*>(readView.tryGetAsset(skinningLink->getId()));
                        if (std::shared_ptr<const Asset> skeletonLink = project.getLinkedAsset(skinningLink->getId(), "Skeleton"))
                        {
                            skeletonPtr = dynamic_cast<const SkeletonAsset*>(readView.tryGetAsset(skeletonLink->getId()));
                        }
                    }

                    if (hasActiveAnimation)
                    {
                        animPtr = dynamic_cast<const AnimationResource*>(readView.tryGetAsset(activeAnimGuid));
                    }

                    const TriangleSubObjectSelection* triangleSelection = nullptr;
                    if (const SelectionEntry* entry = selection.findEntry(assetId))
                    {
                        for (const auto& subObj : entry->getSubObjects())
                        {
                            if (auto triSub = dynamic_cast<const TriangleSubObjectSelection*>(subObj.get()))
                            {
                                triangleSelection = triSub;
                                break;
                            }
                        }
                    }

                    rebuildVerticesAtTime(*triAsset, skinningPtr, skeletonPtr, animPtr, currentTime, triangleSelection);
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
                    lastRevision = triAsset->getRevision();
                }
            }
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

    TriangulationSurfaceModule* activeModule = lockedExclusive ? (lastActiveModule ? lastActiveModule : surfaceModules.front().get()) : resolveAndUpdateActiveModule(renderer, readView);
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

    renderSkeletonOverlay(renderer, readView, sceneData, activeAnimGuid, currentTime);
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
                                                       const ProjectReadView&             readView,
                                                       const Vulcant::Toolkit::SceneData& sceneData,
                                                       const CADacomb::GUID&              activeAnimGuid,
                                                       double                             currentTime)
{
    const Project&               project      = readView.getProject();
    std::shared_ptr<const Asset> skinningLink = project.getLinkedAsset(assetId, "Skinning");
    if (!skinningLink)
    {
        return;
    }

    std::shared_ptr<const Asset> skeletonLink = project.getLinkedAsset(skinningLink->getId(), "Skeleton");
    if (!skeletonLink)
    {
        return;
    }

    const auto* skeletonAsset = dynamic_cast<const SkeletonAsset*>(readView.tryGetAsset(skeletonLink->getId()));
    if (!skeletonAsset || !skeletonAsset->getVisible())
    {
        return;
    }

    const auto& skeleton = skeletonAsset->getSkeleton();
    auto        pose     = skeleton.createRestPose();

    if (!activeAnimGuid.isEmpty())
    {
        if (const auto* anim = dynamic_cast<const AnimationResource*>(readView.tryGetAsset(activeAnimGuid)))
        {
            pose = anim->getClip().evaluate(skeleton, currentTime, anim->isLooping());
        }
    }

    if (!skeletonOverlayRenderer)
    {
        skeletonOverlayRenderer = std::make_unique<SkeletonOverlayRenderer>();
    }

    auto modelMatrices = pose.computeModelMatrices(skeleton);
    skeletonOverlayRenderer->render(renderer, sceneData, uploadedWorldTransform, skeleton, modelMatrices);
}
