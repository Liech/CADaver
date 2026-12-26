#include "StepAssetRenderer.h"

#include "Cad/CadOutline_frag.h"
#include "Cad/CadOutline_vert.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Edge.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Face.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Wire.h"
#include "CADacomb/Geometry/CAD/Interface/Types/CurveType.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Cad/CadFaceSubObjectSelection.h"
#include "Rendering/Renderer.h"
#include "Resources/Material/MaterialResource.h"
#include "Workspace/Preferences/RenderPreferences.h"
#include "Workspace/Selection/SelectionEntry.h"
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
    outlinePipeline.reset();
    selectionMaskDescriptorSet.reset();
    selectionMaskPipeline.reset();
    selectionMaskFragShader.reset();
}

void StepAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    dirty                 = true;
}

void StepAssetRenderer::initializeResources(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    sceneDataUbo                   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    meshParamsUbo                  = device.createUniform(1, sizeof(AssetMeshParams));
    outlineParamsUbo               = device.createUniform(1, sizeof(AssetOutlineParams));
    surfaceIndirectBuffer          = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);
    outlineIndirectBuffer          = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);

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
}

void StepAssetRenderer::appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1)
{
    if (glm::length(p1 - p0) < 1e-7f)
    {
        return;
    }

    Vulcant::Toolkit::MeshVertex v00{ p0, p1, glm::vec3(-1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v01{ p0, p1, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v10{ p1, p0, glm::vec3(1.0f, 0.0f, 0.0f) };
    Vulcant::Toolkit::MeshVertex v11{ p1, p0, glm::vec3(-1.0f, 0.0f, 0.0f) };

    cachedOutlineVertices.push_back(v00);
    cachedOutlineVertices.push_back(v01);
    cachedOutlineVertices.push_back(v11);

    cachedOutlineVertices.push_back(v00);
    cachedOutlineVertices.push_back(v11);
    cachedOutlineVertices.push_back(v10);
}

void StepAssetRenderer::appendEdgeSegments(const CADacomb::CAD::Edge& edge)
{
    std::pair<double, double> range    = edge.getParameterRange();
    size_t                    segments = (edge.getCurveType() == CADacomb::CAD::CurveType::Line) ? 1 : 24;
    double                    tStart   = range.first;
    double                    tSpan    = range.second - range.first;

    glm::vec3 prev = glm::vec3(edge.evaluatePoint(tStart));
    for (size_t i = 1; i <= segments; i++)
    {
        double    t    = tStart + tSpan * (static_cast<double>(i) / static_cast<double>(segments));
        glm::vec3 curr = glm::vec3(edge.evaluatePoint(t));
        appendOutlineQuad(prev, curr);
        prev = curr;
    }
}

void StepAssetRenderer::collectShapeOutlines(const CADacomb::CAD::Shape& shape)
{
    if (const auto* edge = dynamic_cast<const CADacomb::CAD::Edge*>(&shape))
    {
        appendEdgeSegments(*edge);
        return;
    }

    if (const auto* face = dynamic_cast<const CADacomb::CAD::Face*>(&shape))
    {
        for (const auto& wire : face->getWires())
        {
            for (const auto& wireEdge : wire->getEdges())
            {
                appendEdgeSegments(*wireEdge);
            }
        }
        return;
    }

    for (const auto& child : shape.getChildren())
    {
        collectShapeOutlines(*child);
    }
}

void StepAssetRenderer::rebuildGeometry(const CadAsset& cadAsset, const CadFaceSubObjectSelection* faceSelection)
{
    cachedSurfaceVertices.clear();
    cachedOutlineVertices.clear();
    surfaceVertexCount = 0;
    outlineVertexCount = 0;

    const auto& triangulation = cadAsset.getTriangulation();
    const auto& faceIndices   = cadAsset.getTriangleFaceIndices();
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
            bool      isSelected  = faceSelection && (triIdx < faceIndices.size()) && faceSelection->contains(faceIndices[triIdx]);
            glm::vec3 renderColor = isSelected ? highlightColor : lastColor;

            cachedSurfaceVertices.push_back({ p0, normal, renderColor });
            cachedSurfaceVertices.push_back({ p1, normal, renderColor });
            cachedSurfaceVertices.push_back({ p2, normal, renderColor });
        }
    }

    collectShapeOutlines(cadAsset.getCadShape());

    surfaceVertexCount = static_cast<uint32_t>(cachedSurfaceVertices.size());
    outlineVertexCount = static_cast<uint32_t>(cachedOutlineVertices.size());
}

void StepAssetRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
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

    const RenderPreferences& renderPreferences = projectSnapshot.getPreferences().getRenderPreferences();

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

    size_t currentStateRev          = projectSnapshot.getStateRevision();
    size_t currentSelectionRevision = projectSnapshot.getSelectionRevision();
    bool   needsRebuild             = dirty || assetSnapshot.getRevision() != lastRevision || currentSelectionRevision != lastSelectionRevision;
    bool   needsTransform           = currentStateRev != lastTransformStateRev;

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

        std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
        if (!view || !view->isType<CadAsset>())
        {
            return;
        }
        const CadAsset& cadAsset = view->get<CadAsset>();
        uploadedWorldTransform   = cadAsset.getWorldTransform();
        lastTransformStateRev    = currentStateRev;

        if (needsRebuild || lastColor != resolvedColor)
        {
            lastColor             = resolvedColor;
            lastSelectionRevision = currentSelectionRevision;

            std::unique_ptr<SelectionViewRAII> selectionView = assetSnapshot.getSelectionView();
            const CadFaceSubObjectSelection*   faceSelection = nullptr;
            if (selectionView)
            {
                for (const auto& subObj : selectionView->get().getSubObjects())
                {
                    if (auto cadFaceSub = dynamic_cast<const CadFaceSubObjectSelection*>(subObj.get()))
                    {
                        faceSelection = cadFaceSub;
                        break;
                    }
                }
            }

            rebuildGeometry(cadAsset, faceSelection);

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

            dirty        = false;
            lastRevision = assetSnapshot.getRevision();
        }
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);

    meshParams.params.wireframeColor = glm::vec4(renderPreferences.getWireframeColor(), 1.5f);
    meshParams.params.wireframeMode  = renderPreferences.getWireframeMode();
    meshParams.setTransformation(uploadedWorldTransform);
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    AssetOutlineParams outlineParams;
    outlineParams.viewportSize = glm::vec2(targetRes);
    outlineParams.setTransformation(uploadedWorldTransform);
    outlineParamsUbo->uploadToGPU(&outlineParams, 1);

    if ((surfaceVertexCount == 0 && outlineVertexCount == 0) || !drawCmd)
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
