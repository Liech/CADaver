#include "Rendering/Asset/TriangulationAssetRenderer.h"

#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Animation/AnimationResource.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Resources/Texture/TextureResource.h"
#include "Animation/Skinning/TriangulationSkinningResource.h"
#include "Geometry/Triangulation/Attributes/UVResource.h"
#include "Animation/SkeletonAsset.h"
#include "Core/Database/Database.h"
#include "Workspace/Preferences/RenderPreferences.h"
#include "Core/Database/Project.h"
#include "Workspace/Selection/Selection.h"
#include "Workspace/Selection/SelectionEntry.h"
#include "Geometry/Triangulation/TriangleSubObjectSelection.h"
#include "Core/Execution/GatedDatabase.h"
#include "Rendering/Overlay/SkeletonOverlayRenderer.h"
#include "Rendering/Renderer.h"
#include "Rendering/Triangulation/DefaultSurfaceModule.h"
#include "Rendering/Triangulation/IndexedFaceColorModule.h"
#include "Rendering/Triangulation/TexturedSurfaceModule.h"
#include "Rendering/Triangulation/TriangulationSurfaceModule.h"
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

TriangulationAssetRenderer::TriangulationAssetRenderer(std::shared_ptr<const TriangulationAsset> assetInput)
  : asset(std::move(assetInput))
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

void TriangulationAssetRenderer::setAsset(const std::shared_ptr<const Asset>& newAsset)
{
    asset = std::dynamic_pointer_cast<const TriangulationAsset>(newAsset);
    dirty = true;
}

std::shared_ptr<const AnimationResource> TriangulationAssetRenderer::resolveActiveAnimation(const Renderer& renderer) const
{
    if (!asset)
    {
        return nullptr;
    }

    const Project& project  = renderer.getProject();
    auto           skinning = std::dynamic_pointer_cast<const TriangulationSkinningResource>(project.getLinkedAsset(asset->getId(), "Skinning"));
    if (!skinning)
    {
        return nullptr;
    }

    auto skeleton = std::dynamic_pointer_cast<const SkeletonAsset>(project.getLinkedAsset(skinning->getId(), "Skeleton"));
    if (!skeleton)
    {
        return nullptr;
    }

    for (const std::shared_ptr<const Asset>& linkedAsset : project.getLinkedAssets(skeleton->getId(), "Animation"))
    {
        auto animation = std::dynamic_pointer_cast<const AnimationResource>(linkedAsset);
        if (animation && animation->getVisible())
        {
            return animation;
        }
    }

    return nullptr;
}

void TriangulationAssetRenderer::rebuildVertices()
{
    rebuildVerticesAtTime(nullptr, nullptr, nullptr, 0.0, nullptr);
}

void TriangulationAssetRenderer::rebuildVerticesAtTime(const std::shared_ptr<const TriangulationSkinningResource>& skinningResource,
                                                       const std::shared_ptr<const SkeletonAsset>&                 skeletonAsset,
                                                       const std::shared_ptr<const AnimationResource>&             selectedAnimation,
                                                       double                                                      animationTime,
                                                       const TriangleSubObjectSelection*                           triangleSelection)
{
    cachedVertices.clear();
    if (!asset || asset->getTriangulation().indices.empty())
    {
        vertexCount = 0;
        return;
    }

    const auto&                    triangulation   = asset->getTriangulation();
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

    lastColor                = asset->getMeshColor();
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

TriangulationSurfaceModule* TriangulationAssetRenderer::resolveActiveModule(const Renderer& renderer, const Asset*& outResource) const
{
    outResource            = nullptr;
    const Project& project = renderer.getProject();

    std::shared_ptr<const FaceValuesResource> linkedFaceValues = std::dynamic_pointer_cast<const FaceValuesResource>(project.getLinkedAsset(asset->getId(), "FaceValues"));
    if (linkedFaceValues && linkedFaceValues->getVisible())
    {
        for (const auto& module : surfaceModules)
        {
            if (module->isCompatible(linkedFaceValues->getType()))
            {
                outResource = linkedFaceValues.get();
                return module.get();
            }
        }
    }

    std::shared_ptr<const UVResource> linkedUV = std::dynamic_pointer_cast<const UVResource>(project.getLinkedAsset(asset->getId(), "UV"));
    bool                              hasUVs   = linkedUV && linkedUV->getVisible() && linkedUV->getUVs().getCornerCount() > 0;

    if (hasUVs)
    {
        std::shared_ptr<const TextureResource> linkedTexture = project.getLinkedTexture(asset->getId());
        if (linkedTexture && linkedTexture->getVisible() && !linkedTexture->getTexture().isEmpty())
        {
            for (const auto& module : surfaceModules)
            {
                auto* texturedModule = dynamic_cast<TexturedSurfaceModule*>(module.get());
                if (texturedModule)
                {
                    texturedModule->setTextureResource(linkedTexture);
                    texturedModule->setUVResource(linkedUV);
                    return texturedModule;
                }
            }
        }
    }

    return surfaceModules.front().get();
}

void TriangulationAssetRenderer::render(Renderer& renderer, GatedDatabase& gatedDatabase, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!asset)
    {
        return;
    }

    if (!vertShader)
    {
        initializeResources(renderer);
        dirty = true;
    }

    const RenderPreferences& renderPreferences = renderer.getRenderPreferences();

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

    sceneDataUbo->uploadToGPU(&sceneData, 1);

    meshParams.params.wireframeColor = glm::vec4(renderPreferences.getWireframeColor(), 1.5f);
    meshParams.params.wireframeMode  = renderPreferences.getWireframeMode();
    meshParams.setTransformation(asset->getWorldTransform());
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    const Selection& selection                = renderer.getSelection();
    size_t           currentSelectionRevision = selection.getRevision();

    auto           activeAnimation = resolveActiveAnimation(renderer);
    CADacomb::GUID activeAnimGuid  = activeAnimation ? activeAnimation->getId() : CADacomb::GUID();
    double         currentTime     = 0.0;
    if (activeAnimation)
    {
        size_t currentStateRevision = gatedDatabase.getStateRevision();
        if (currentStateRevision != lastTimeStateRevision)
        {
            lastTimeStateRevision  = currentStateRevision;
            Polyglot::Node timeRes = gatedDatabase.execute({
              {    "type", "GetCurrentTime" },
              { "version",                1 }
            });
            if (timeRes.contains("currentTime"))
            {
                cachedCurrentTime = timeRes["currentTime"].asDouble();
            }
        }
        currentTime = cachedCurrentTime;
    }

    bool animationChanged = (activeAnimGuid != lastAnimationGuid) || (activeAnimation && currentTime != lastAnimationTime);
    if (dirty || asset->getRevision() != lastRevision || lastColor != asset->getMeshColor() || currentSelectionRevision != lastSelectionRevision || animationChanged || !vertexBuffer)
    {
        lastColor                       = asset->getMeshColor();
        lastSelectionRevision           = currentSelectionRevision;
        lastAnimationGuid               = activeAnimGuid;
        lastAnimationTime               = currentTime;
        const Project& project          = renderer.getProject();
        auto           skinningResource = std::dynamic_pointer_cast<const TriangulationSkinningResource>(project.getLinkedAsset(asset->getId(), "Skinning"));
        auto           skeletonAsset    = skinningResource ? std::dynamic_pointer_cast<const SkeletonAsset>(project.getLinkedAsset(skinningResource->getId(), "Skeleton")) : nullptr;

        const TriangleSubObjectSelection* triangleSelection = nullptr;
        const SelectionEntry*             selectionEntry    = selection.findEntry(asset->getId());
        if (selectionEntry)
        {
            for (const auto& subObj : selectionEntry->getSubObjects())
            {
                if (auto triSub = dynamic_cast<const TriangleSubObjectSelection*>(subObj.get()))
                {
                    triangleSelection = triSub;
                    break;
                }
            }
        }

        rebuildVerticesAtTime(skinningResource, skeletonAsset, activeAnimation, currentTime, triangleSelection);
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
        lastRevision = asset->getRevision();
    }

    if (vertexCount == 0 || !vertexBuffer || !drawCmd)
    {
        return;
    }

    const Asset*                activeResource = nullptr;
    TriangulationSurfaceModule* activeModule   = resolveActiveModule(renderer, activeResource);
    activeModule->update(renderer.getDevice(), *asset, activeResource);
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

    renderSkeletonOverlay(renderer, sceneData, activeAnimation, currentTime);
}

void TriangulationAssetRenderer::renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!asset || vertexCount == 0 || !vertexBuffer || !drawCmd || !vertShader)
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

void TriangulationAssetRenderer::renderSkeletonOverlay(Renderer&                                       renderer,
                                                       const Vulcant::Toolkit::SceneData&              sceneData,
                                                       const std::shared_ptr<const AnimationResource>& activeAnimation,
                                                       double                                          currentTime)
{
    const Project& project  = renderer.getProject();
    auto           skinning = std::dynamic_pointer_cast<const TriangulationSkinningResource>(project.getLinkedAsset(asset->getId(), "Skinning"));
    if (!skinning)
    {
        return;
    }

    auto skeletonAsset = std::dynamic_pointer_cast<const SkeletonAsset>(project.getLinkedAsset(skinning->getId(), "Skeleton"));
    if (!skeletonAsset || !skeletonAsset->getVisible())
    {
        return;
    }

    const auto& skeleton = skeletonAsset->getSkeleton();
    auto        pose     = skeleton.createRestPose();

    if (activeAnimation)
    {
        const auto& clip = activeAnimation->getClip();
        pose             = clip.evaluate(skeleton, currentTime, activeAnimation->isLooping());
    }

    if (!skeletonOverlayRenderer)
    {
        skeletonOverlayRenderer = std::make_unique<SkeletonOverlayRenderer>();
    }

    auto modelMatrices = pose.computeModelMatrices(skeleton);
    skeletonOverlayRenderer->render(renderer, sceneData, asset->getWorldTransform(), skeleton, modelMatrices);
}
