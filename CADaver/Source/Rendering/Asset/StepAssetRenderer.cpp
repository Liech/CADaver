#include "StepAssetRenderer.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADaverClient/Workspace/Preferences/Preferences.h"
#include "CADaverClient/Workspace/Preferences/RenderPreferences.h"
#include "CADaverClient/Workspace/Selection.h"
#include "Cad/CadOutline_frag.h"
#include "Cad/CadOutline_vert.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Cad/CadEdgeSubObjectSelection.h"
#include "Geometry/Cad/CadFaceSubObjectSelection.h"
#include "Geometry/Cad/CadVertexSubObjectSelection.h"
#include "Rendering/Renderer.h"
#include "Resources/Material/MaterialResource.h"
#include "Selection/SelectionMask_frag.h"
#include "Triangulation/Triangulation_Default_frag.h"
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

#include <algorithm>
#include <array>

StepAssetRenderer::StepAssetRenderer() {}

StepAssetRenderer::~StepAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    surfaceDescriptorSet.reset();
    surfacePipeline.reset();
    outlineDescriptorSet.reset();
    highlightOutlineDescriptorSet.reset();
    baseVertexDescriptorSet.reset();
    highlightVertexDescriptorSet.reset();
    outlinePipeline.reset();
    selectionMaskDescriptorSet.reset();
    selectionMaskPipeline.reset();
    selectionMaskFragShader.reset();
}

void StepAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId                = newAssetId;
    lastTransformStateRev  = std::numeric_limits<size_t>::max();
    lastShapeIndexRevision = std::numeric_limits<size_t>::max();
    dirty                  = true;
}

void StepAssetRenderer::initializeResources(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    sceneDataUbo                   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    meshParamsUbo                  = device.createUniform(1, sizeof(AssetMeshParams));
    outlineParamsUbo               = device.createUniform(1, sizeof(AssetOutlineParams));
    highlightOutlineParamsUbo      = device.createUniform(1, sizeof(AssetOutlineParams));
    baseVertexParamsUbo            = device.createUniform(1, sizeof(AssetOutlineParams));
    highlightVertexParamsUbo       = device.createUniform(1, sizeof(AssetOutlineParams));
    surfaceIndirectBuffer          = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);
    outlineIndirectBuffer          = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);
    highlightOutlineIndirectBuffer = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);
    baseVertexIndirectBuffer       = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);
    highlightVertexIndirectBuffer  = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);

    auto sVertSpirv   = std::vector<uint32_t>(Triangulation_vert_spirv, Triangulation_vert_spirv + Triangulation_vert_spirv_sizeInBytes / sizeof(uint32_t));
    auto sFragSpirv   = std::vector<uint32_t>(Triangulation_Default_frag_spirv, Triangulation_Default_frag_spirv + Triangulation_Default_frag_spirv_sizeInBytes / sizeof(uint32_t));
    surfaceVertShader = device.createShader(sVertSpirv);
    surfaceFragShader = device.createShader(sFragSpirv);

    auto oVertSpirv   = std::vector<uint32_t>(CadOutline_vert_spirv, CadOutline_vert_spirv + CadOutline_vert_spirv_sizeInBytes / sizeof(uint32_t));
    auto oFragSpirv   = std::vector<uint32_t>(CadOutline_frag_spirv, CadOutline_frag_spirv + CadOutline_frag_spirv_sizeInBytes / sizeof(uint32_t));
    outlineVertShader = device.createShader(oVertSpirv);
    outlineFragShader = device.createShader(oFragSpirv);

    drawCmd = device.createGraphicCommand();
}

void StepAssetRenderer::invalidatePipelines()
{
    surfaceDescriptorSet.reset();
    surfacePipeline.reset();
    outlineDescriptorSet.reset();
    highlightOutlineDescriptorSet.reset();
    baseVertexDescriptorSet.reset();
    highlightVertexDescriptorSet.reset();
    outlinePipeline.reset();
    selectionMaskDescriptorSet.reset();
    selectionMaskPipeline.reset();
    lastMaskImage = nullptr;
}

void StepAssetRenderer::ensureSelectionMaskPipeline(Renderer& renderer, Vulcant::VulcantImage& maskImage)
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
        std::vector<Vulcant::VulcantShader*> shaders          = { selectionMaskFragShader.get(), surfaceVertShader.get() };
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

void StepAssetRenderer::ensurePipelines(Renderer& renderer)
{
    Vulcant::VulcantDevice&             device           = renderer.getDevice();
    std::vector<Vulcant::VulcantImage*> colorAttachments = { &renderer.getColor(), &renderer.getNormal() };

    if (!surfacePipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders = { surfaceFragShader.get(), surfaceVertShader.get() };
        Vulcant::VulcantRasterizationConfig  rasterConfig;
        rasterConfig.setCullMode(lastCullMode);
        rasterConfig.setClear(false);
        surfacePipeline = device.createVulcanGraphicPipeline(shaders, colorAttachments, &renderer.getDepth(), nullptr, rasterConfig);
    }

    if (!surfaceDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), meshParamsUbo->asResource() });
        surfaceDescriptorSet = device.createSet(sets, *surfaceFragShader);
    }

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

    if (!highlightOutlineDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), highlightOutlineParamsUbo->asResource() });
        highlightOutlineDescriptorSet = device.createSet(sets, *outlineFragShader);
    }

    if (!baseVertexDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), baseVertexParamsUbo->asResource() });
        baseVertexDescriptorSet = device.createSet(sets, *outlineFragShader);
    }

    if (!highlightVertexDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), highlightVertexParamsUbo->asResource() });
        highlightVertexDescriptorSet = device.createSet(sets, *outlineFragShader);
    }
}

void StepAssetRenderer::appendOutlineQuad(std::vector<Vulcant::Toolkit::MeshVertex>& target, const glm::vec3& p0, const glm::vec3& p1)
{
    if (glm::length(p1 - p0) < 1e-7f)
    {
        return;
    }

    Vulcant::Toolkit::MeshVertex v00{ p0, p1, glm::vec3(-1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v01{ p0, p1, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v10{ p1, p0, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v11{ p1, p0, glm::vec3(-1.0f, 0.0f, 0.0f) };

    target.push_back(v00);
    target.push_back(v01);
    target.push_back(v11);

    target.push_back(v00);
    target.push_back(v11);
    target.push_back(v10);
}

void StepAssetRenderer::appendVertexMarkerQuad(std::vector<Vulcant::Toolkit::MeshVertex>& target, const glm::vec3& center)
{
    Vulcant::Toolkit::MeshVertex v00{ center, center, glm::vec3(-1.0f, -1.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v01{ center, center, glm::vec3(1.0f, -1.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v10{ center, center, glm::vec3(1.0f, 1.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v11{ center, center, glm::vec3(-1.0f, 1.0f, 0.0f) };

    target.push_back(v00);
    target.push_back(v01);
    target.push_back(v10);

    target.push_back(v00);
    target.push_back(v10);
    target.push_back(v11);
}

void StepAssetRenderer::rebuildGeometry(const CadAsset&                    cadAsset,
                                        const CadFaceSubObjectSelection*   faceSelection,
                                        const CadEdgeSubObjectSelection*   edgeSelection,
                                        const CadVertexSubObjectSelection* vertexSelection)
{
    cachedSurfaceVertices.clear();
    cachedOutlineVertices.clear();
    cachedHighlightOutlineVertices.clear();
    cachedBaseVertexVertices.clear();
    cachedHighlightVertexVertices.clear();
    surfaceVertexCount          = 0;
    outlineVertexCount          = 0;
    highlightOutlineVertexCount = 0;
    baseVertexCount             = 0;
    highlightVertexCount        = 0;

    if (cadAsset.getRevision() != lastShapeIndexRevision)
    {
        cachedShapeIndex.build(cadAsset.getCadShape());
        lastShapeIndexRevision = cadAsset.getRevision();
    }

    const auto& triangulation  = cadAsset.getTriangulation();
    const auto& faceIds        = cadAsset.getTriangleFaceIds();
    glm::vec3   highlightColor = glm::mix(lastColor, glm::vec3(1.0f, 0.55f, 0.05f), 0.78f);

    if (!triangulation.indices.empty())
    {
        cachedSurfaceVertices.reserve(triangulation.indices.size());

        for (size_t i = 0; i + 2 < triangulation.indices.size(); i += 3)
        {
            size_t idx0 = triangulation.indices[i];
            size_t idx1 = triangulation.indices[i + 1];
            size_t idx2 = triangulation.indices[i + 2];

            if (idx0 >= triangulation.vertices.size() || idx1 >= triangulation.vertices.size() || idx2 >= triangulation.vertices.size())
            {
                continue;
            }

            glm::vec3 p0 = glm::vec3(triangulation.vertices[idx0]);
            glm::vec3 p1 = glm::vec3(triangulation.vertices[idx1]);
            glm::vec3 p2 = glm::vec3(triangulation.vertices[idx2]);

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

            size_t    triIdx      = i / 3;
            bool      isSelected  = faceSelection && (triIdx < faceIds.size()) && faceSelection->contains(faceIds[triIdx]);
            glm::vec3 renderColor = isSelected ? highlightColor : lastColor;

            cachedSurfaceVertices.push_back({ p0, normal, renderColor });
            cachedSurfaceVertices.push_back({ p1, normal, renderColor });
            cachedSurfaceVertices.push_back({ p2, normal, renderColor });
        }
    }

    for (size_t edgeIndex = 0; edgeIndex < cachedShapeIndex.getEdgeCount(); edgeIndex++)
    {
        long                                       edgeId     = cachedShapeIndex.getEdgeId(edgeIndex);
        bool                                       isSelected = edgeSelection && edgeSelection->contains(edgeId);
        std::vector<Vulcant::Toolkit::MeshVertex>& target     = isSelected ? cachedHighlightOutlineVertices : cachedOutlineVertices;
        const std::vector<glm::dvec3>&             polyline   = cachedShapeIndex.getEdgePolyline(edgeIndex);
        for (size_t s = 0; s + 1 < polyline.size(); s++)
        {
            appendOutlineQuad(target, glm::vec3(polyline[s]), glm::vec3(polyline[s + 1]));
        }
    }

    for (size_t vertexIndex = 0; vertexIndex < cachedShapeIndex.getVertexCount(); vertexIndex++)
    {
        bool                                       isSelected = vertexSelection && vertexSelection->contains(cachedShapeIndex.getVertexId(vertexIndex));
        std::vector<Vulcant::Toolkit::MeshVertex>& target     = isSelected ? cachedHighlightVertexVertices : cachedBaseVertexVertices;
        appendVertexMarkerQuad(target, glm::vec3(cachedShapeIndex.getVertexPosition(vertexIndex)));
    }

    surfaceVertexCount          = static_cast<uint32_t>(cachedSurfaceVertices.size());
    outlineVertexCount          = static_cast<uint32_t>(cachedOutlineVertices.size());
    highlightOutlineVertexCount = static_cast<uint32_t>(cachedHighlightOutlineVertices.size());
    baseVertexCount             = static_cast<uint32_t>(cachedBaseVertexVertices.size());
    highlightVertexCount        = static_cast<uint32_t>(cachedHighlightVertexVertices.size());
}

void StepAssetRenderer::render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    if (!surfaceVertShader)
    {
        initializeResources(renderer);
        dirty = true;
    }

    const RenderPreferences& renderPreferences = preferences.getRenderPreferences();

    glm::ivec2               targetRes      = renderer.getColor().getResolution();
    Vulcant::VulcantCullMode targetCullMode = static_cast<Vulcant::VulcantCullMode>(renderPreferences.getCullMode());
    if (targetRes != lastResolution || targetCullMode != lastCullMode)
    {
        lastResolution = targetRes;
        lastCullMode   = targetCullMode;
        invalidatePipelines();
        if (targetRes.x > 0 && targetRes.y > 0)
        {
            drawCmd = renderer.getDevice().createGraphicCommand();
        }
    }

    if (const auto* cadAsset = dynamic_cast<const CadAsset*>(readView.tryGetAsset(assetId)))
    {
        glm::vec3 resolvedColor(0.75f, 0.78f, 0.82f);
        if (std::shared_ptr<const Asset> linkedMat = readView.getProject().getLinkedAsset(assetId, "Material"))
        {
            if (const auto* material = dynamic_cast<const MaterialResource*>(readView.tryGetAsset(linkedMat->getId())))
            {
                resolvedColor = material->getColor();
            }
        }

        size_t currentTransformRev      = readView.getTransformRevision();
        size_t currentSelectionRevision = selection.getRevision();
        bool   needsRebuild             = dirty || cadAsset->getRevision() != lastRevision || currentSelectionRevision != lastSelectionRevision || lastColor != resolvedColor;
        bool   needsTransform           = currentTransformRev != lastTransformStateRev;

        if (needsRebuild || needsTransform)
        {
            uploadedWorldTransform = cadAsset->getWorldTransform();
            lastTransformStateRev  = currentTransformRev;

            if (needsRebuild)
            {
                lastColor             = resolvedColor;
                lastSelectionRevision = currentSelectionRevision;

                const CadFaceSubObjectSelection*   faceSelection   = nullptr;
                const CadEdgeSubObjectSelection*   edgeSelection   = nullptr;
                const CadVertexSubObjectSelection* vertexSelection = nullptr;
                if (const SelectionEntry* entry = selection.findEntry(assetId))
                {
                    for (const auto& subObj : entry->getSubObjects())
                    {
                        if (auto cadFaceSub = dynamic_cast<const CadFaceSubObjectSelection*>(subObj.get()))
                        {
                            faceSelection = cadFaceSub;
                        }
                        else if (auto cadEdgeSub = dynamic_cast<const CadEdgeSubObjectSelection*>(subObj.get()))
                        {
                            edgeSelection = cadEdgeSub;
                        }
                        else if (auto cadVertexSub = dynamic_cast<const CadVertexSubObjectSelection*>(subObj.get()))
                        {
                            vertexSelection = cadVertexSub;
                        }
                    }
                }

                rebuildGeometry(*cadAsset, faceSelection, edgeSelection, vertexSelection);

                if (surfaceVertexCount > 0)
                {
                    surfaceVertexBuffer = renderer.getDevice().createVertexBuffer(surfaceVertexCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
                    surfaceVertexBuffer->uploadToGPU(cachedSurfaceVertices.data(), surfaceVertexCount, 0);
                    uint32_t indirectCmd[4] = { surfaceVertexCount, 1u, 0u, 0u };
                    surfaceIndirectBuffer->uploadToGPU(indirectCmd, 1);
                }
                else
                {
                    surfaceVertexBuffer.reset();
                }

                if (outlineVertexCount > 0)
                {
                    outlineVertexBuffer = renderer.getDevice().createVertexBuffer(outlineVertexCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
                    outlineVertexBuffer->uploadToGPU(cachedOutlineVertices.data(), outlineVertexCount, 0);
                    uint32_t indirectCmd[4] = { outlineVertexCount, 1u, 0u, 0u };
                    outlineIndirectBuffer->uploadToGPU(indirectCmd, 1);
                }
                else
                {
                    outlineVertexBuffer.reset();
                }

                if (highlightOutlineVertexCount > 0)
                {
                    highlightOutlineVertexBuffer = renderer.getDevice().createVertexBuffer(highlightOutlineVertexCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
                    highlightOutlineVertexBuffer->uploadToGPU(cachedHighlightOutlineVertices.data(), highlightOutlineVertexCount, 0);
                    uint32_t indirectCmd[4] = { highlightOutlineVertexCount, 1u, 0u, 0u };
                    highlightOutlineIndirectBuffer->uploadToGPU(indirectCmd, 1);
                }
                else
                {
                    highlightOutlineVertexBuffer.reset();
                }

                if (baseVertexCount > 0)
                {
                    baseVertexVertexBuffer = renderer.getDevice().createVertexBuffer(baseVertexCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
                    baseVertexVertexBuffer->uploadToGPU(cachedBaseVertexVertices.data(), baseVertexCount, 0);
                    uint32_t indirectCmd[4] = { baseVertexCount, 1u, 0u, 0u };
                    baseVertexIndirectBuffer->uploadToGPU(indirectCmd, 1);
                }
                else
                {
                    baseVertexVertexBuffer.reset();
                }

                if (highlightVertexCount > 0)
                {
                    highlightVertexVertexBuffer = renderer.getDevice().createVertexBuffer(highlightVertexCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
                    highlightVertexVertexBuffer->uploadToGPU(cachedHighlightVertexVertices.data(), highlightVertexCount, 0);
                    uint32_t indirectCmd[4] = { highlightVertexCount, 1u, 0u, 0u };
                    highlightVertexIndirectBuffer->uploadToGPU(indirectCmd, 1);
                }
                else
                {
                    highlightVertexVertexBuffer.reset();
                }

                dirty        = false;
                lastRevision = cadAsset->getRevision();
            }
        }
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);

    meshParams.params.wireframeColor = glm::vec4(renderPreferences.getWireframeColor(), 1.5f);
    meshParams.params.wireframeMode  = renderPreferences.getWireframeMode();
    meshParams.setTransformation(uploadedWorldTransform);
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    AssetOutlineParams outlineParams;
    outlineParams.viewportSize   = glm::vec2(targetRes);
    outlineParams.depthBiasScale = 1.0f;
    outlineParams.setTransformation(uploadedWorldTransform);
    outlineParamsUbo->uploadToGPU(&outlineParams, 1);

    AssetOutlineParams highlightParams;
    highlightParams.lineColor      = glm::vec4(1.0f, 0.55f, 0.05f, 4.5f);
    highlightParams.viewportSize   = glm::vec2(targetRes);
    highlightParams.depthBiasScale = 1.5f;
    highlightParams.setTransformation(uploadedWorldTransform);
    highlightOutlineParamsUbo->uploadToGPU(&highlightParams, 1);

    AssetOutlineParams baseVertexParams;
    baseVertexParams.lineColor      = glm::vec4(0.22f, 0.72f, 0.95f, 6.5f);
    baseVertexParams.viewportSize   = glm::vec2(targetRes);
    baseVertexParams.depthBiasScale = 1.35f;
    baseVertexParams.setTransformation(uploadedWorldTransform);
    baseVertexParamsUbo->uploadToGPU(&baseVertexParams, 1);

    AssetOutlineParams vertexParams;
    vertexParams.lineColor      = glm::vec4(1.0f, 0.82f, 0.05f, 10.0f);
    vertexParams.viewportSize   = glm::vec2(targetRes);
    vertexParams.depthBiasScale = 2.0f;
    vertexParams.setTransformation(uploadedWorldTransform);
    highlightVertexParamsUbo->uploadToGPU(&vertexParams, 1);

    if ((surfaceVertexCount == 0 && outlineVertexCount == 0 && highlightOutlineVertexCount == 0 && baseVertexCount == 0 && highlightVertexCount == 0) || !drawCmd)
    {
        return;
    }

    ensurePipelines(renderer);

    if (surfaceVertexCount > 0 && surfaceVertexBuffer)
    {
        drawCmd->wait();
        drawCmd->startRecord();
        drawCmd->beginRendering(*surfacePipeline);
        drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
        drawCmd->drawIndirect(*surfaceIndirectBuffer, surfaceDescriptorSet.get(), surfaceVertexBuffer.get());
        drawCmd->endRendering();
        drawCmd->endRecord();
        drawCmd->runAsync();
        drawCmd->wait();
    }
    if (outlineVertexCount > 0 && outlineVertexBuffer)
    {
        drawCmd->wait();
        drawCmd->startRecord();
        drawCmd->beginRendering(*outlinePipeline);
        drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
        drawCmd->drawIndirect(*outlineIndirectBuffer, outlineDescriptorSet.get(), outlineVertexBuffer.get());
        drawCmd->endRendering();
        drawCmd->endRecord();
        drawCmd->runAsync();
        drawCmd->wait();
    }
    if (baseVertexCount > 0 && baseVertexVertexBuffer)
    {
        drawCmd->wait();
        drawCmd->startRecord();
        drawCmd->beginRendering(*outlinePipeline);
        drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
        drawCmd->drawIndirect(*baseVertexIndirectBuffer, baseVertexDescriptorSet.get(), baseVertexVertexBuffer.get());
        drawCmd->endRendering();
        drawCmd->endRecord();
        drawCmd->runAsync();
        drawCmd->wait();
    }
}

void StepAssetRenderer::renderSubObjectHighlights(Renderer& renderer, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty() || (highlightOutlineVertexCount == 0 && highlightVertexCount == 0) || !drawCmd || !outlineVertShader)
    {
        return;
    }

    if (lastResolution.x <= 0 || lastResolution.y <= 0)
    {
        return;
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);
    ensurePipelines(renderer);

    if (highlightOutlineVertexCount > 0 && highlightOutlineVertexBuffer)
    {
        drawCmd->wait();
        drawCmd->startRecord();
        drawCmd->beginRendering(*outlinePipeline);
        drawCmd->setViewportAndScissor(glm::uvec2(lastResolution.x, lastResolution.y));
        drawCmd->drawIndirect(*highlightOutlineIndirectBuffer, highlightOutlineDescriptorSet.get(), highlightOutlineVertexBuffer.get());
        drawCmd->endRendering();
        drawCmd->endRecord();
        drawCmd->runAsync();
        drawCmd->wait();
    }

    if (highlightVertexCount > 0 && highlightVertexVertexBuffer)
    {
        drawCmd->wait();
        drawCmd->startRecord();
        drawCmd->beginRendering(*outlinePipeline);
        drawCmd->setViewportAndScissor(glm::uvec2(lastResolution.x, lastResolution.y));
        drawCmd->drawIndirect(*highlightVertexIndirectBuffer, highlightVertexDescriptorSet.get(), highlightVertexVertexBuffer.get());
        drawCmd->endRendering();
        drawCmd->endRecord();
        drawCmd->runAsync();
        drawCmd->wait();
    }
}

void StepAssetRenderer::renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty() || surfaceVertexCount == 0 || !surfaceVertexBuffer || !drawCmd || !surfaceVertShader)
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
    drawCmd->drawIndirect(*surfaceIndirectBuffer, selectionMaskDescriptorSet.get(), surfaceVertexBuffer.get());
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}
