#include "Rendering/Overlay/CadExtrudePreviewRenderer.h"

#include "Cad/CadOutline_frag.h"
#include "Cad/CadOutline_vert.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Geometry/Cad/CadAsset.h"
#include "Rendering/Overlay/CadExtrudePreviewState.h"
#include "Rendering/Renderer.h"
#include "Triangulation/Triangulation_Default_frag.h"
#include "Triangulation/Triangulation_vert.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicPipeline.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Graphic/VulcantRasterizationConfig.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantShader.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

CadExtrudePreviewRenderer::CadExtrudePreviewRenderer() {}

CadExtrudePreviewRenderer::~CadExtrudePreviewRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    invalidatePipelines();
}

void CadExtrudePreviewRenderer::invalidatePipelines()
{
    surfaceDescriptorSet.reset();
    surfacePipeline.reset();
    outlineDescriptorSet.reset();
    outlinePipeline.reset();
    xrayOutlinePipeline.reset();
}

void CadExtrudePreviewRenderer::initializeResources(Renderer& renderer)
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

void CadExtrudePreviewRenderer::ensurePipelines(Renderer& renderer)
{
    Vulcant::VulcantDevice&             device           = renderer.getDevice();
    std::vector<Vulcant::VulcantImage*> colorAttachments = { &renderer.getColor(), &renderer.getNormal() };

    if (!surfacePipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders = { surfaceFragShader.get(), surfaceVertShader.get() };
        Vulcant::VulcantRasterizationConfig  rasterConfig;
        rasterConfig.setCullMode(Vulcant::VulcantCullMode::None);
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

    if (!xrayOutlinePipeline)
    {
        std::vector<Vulcant::VulcantShader*> shaders = { outlineFragShader.get(), outlineVertShader.get() };
        Vulcant::VulcantRasterizationConfig  rasterConfig;
        rasterConfig.setCullMode(Vulcant::VulcantCullMode::None);
        rasterConfig.setClear(false);
        xrayOutlinePipeline = device.createVulcanGraphicPipeline(shaders, colorAttachments, nullptr, nullptr, rasterConfig);
    }

    if (!outlineDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), outlineParamsUbo->asResource() });
        outlineDescriptorSet = device.createSet(sets, *outlineFragShader);
    }
}

void CadExtrudePreviewRenderer::appendOutlineQuad(const glm::vec3& p0, const glm::vec3& p1)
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

void CadExtrudePreviewRenderer::rebuildFaceCaches(const CadAsset& asset, CadExtrudePreviewState& state)
{
    faceCaches.clear();

    const auto& triangulation = asset.getTriangulation();
    const auto& faceIndices   = asset.getTriangleFaceIndices();
    const auto& selectedFaces = state.getFaceIndices();

    std::map<size_t, std::vector<size_t>> faceTriangles;
    for (size_t triIdx = 0; triIdx < faceIndices.size(); triIdx++)
    {
        size_t faceIdx = faceIndices[triIdx];
        if (selectedFaces.count(faceIdx) > 0 && (triIdx * 3 + 2) < triangulation.indices.size())
        {
            faceTriangles[faceIdx].push_back(triIdx);
        }
    }

    glm::dvec3 totalCentroidLocal(0.0);
    glm::dvec3 totalNormalLocal(0.0);
    double     totalArea = 0.0;
    glm::dvec3 fallbackNormalLocal(0.0, 0.0, 1.0);
    bool       hasFallbackNormal = false;

    for (const auto& pair : faceTriangles)
    {
        const std::vector<size_t>& tris = pair.second;
        CadExtrudePreviewFaceCache cache;

        glm::dvec3                               faceNormalAccum(0.0);
        std::map<std::pair<size_t, size_t>, int> edgeCounts;
        std::vector<std::pair<size_t, size_t>>   directedEdges;
        directedEdges.reserve(tris.size() * 3);

        for (size_t triIdx : tris)
        {
            size_t i0 = triangulation.indices[triIdx * 3];
            size_t i1 = triangulation.indices[triIdx * 3 + 1];
            size_t i2 = triangulation.indices[triIdx * 3 + 2];
            if (i0 >= triangulation.vertices.size() || i1 >= triangulation.vertices.size() || i2 >= triangulation.vertices.size())
            {
                continue;
            }

            glm::vec3 p0 = glm::vec3(triangulation.vertices[i0]);
            glm::vec3 p1 = glm::vec3(triangulation.vertices[i1]);
            glm::vec3 p2 = glm::vec3(triangulation.vertices[i2]);

            glm::dvec3 crossD = glm::cross(glm::dvec3(p1 - p0), glm::dvec3(p2 - p0));
            double     area2  = glm::length(crossD);
            glm::vec3  triNormal(0.0f, 0.0f, 1.0f);
            if (area2 > 1e-12)
            {
                triNormal = glm::vec3(crossD / area2);
                faceNormalAccum += crossD;
                totalNormalLocal += crossD;
                totalCentroidLocal += (glm::dvec3(p0) + glm::dvec3(p1) + glm::dvec3(p2)) * (area2 / 3.0);
                totalArea += area2;
            }

            cache.addTriangle(p0, p1, p2, triNormal);

            std::pair<size_t, size_t> e0(i0, i1);
            std::pair<size_t, size_t> e1(i1, i2);
            std::pair<size_t, size_t> e2(i2, i0);
            directedEdges.push_back(e0);
            directedEdges.push_back(e1);
            directedEdges.push_back(e2);
            edgeCounts[std::make_pair(std::min(i0, i1), std::max(i0, i1))]++;
            edgeCounts[std::make_pair(std::min(i1, i2), std::max(i1, i2))]++;
            edgeCounts[std::make_pair(std::min(i2, i0), std::max(i2, i0))]++;
        }

        double faceNormalLen = glm::length(faceNormalAccum);
        if (faceNormalLen > 1e-12)
        {
            glm::dvec3 unitNormal = faceNormalAccum / faceNormalLen;
            cache.setNormalLocal(glm::vec3(unitNormal));
            if (!hasFallbackNormal)
            {
                fallbackNormalLocal = unitNormal;
                hasFallbackNormal   = true;
            }
        }

        for (const auto& edge : directedEdges)
        {
            std::pair<size_t, size_t> undirected(std::min(edge.first, edge.second), std::max(edge.first, edge.second));
            if (edgeCounts[undirected] == 1)
            {
                cache.addBoundaryEdge(glm::vec3(triangulation.vertices[edge.first]), glm::vec3(triangulation.vertices[edge.second]));
            }
        }

        if (!cache.getTrianglePositions().empty())
        {
            faceCaches.push_back(std::move(cache));
        }
    }

    if (totalArea > 1e-12)
    {
        glm::dvec3 centroidLocal = totalCentroidLocal / totalArea;
        glm::dvec3 normalLocal   = (glm::length(totalNormalLocal) > 1e-6) ? glm::normalize(totalNormalLocal) : fallbackNormalLocal;

        glm::dmat4 worldTransform = asset.getWorldTransform();
        glm::dvec3 originWorld    = glm::dvec3(worldTransform * glm::dvec4(centroidLocal, 1.0));
        glm::dmat3 normalMatrix   = glm::transpose(glm::inverse(glm::dmat3(worldTransform)));
        glm::dvec3 normalWorld    = normalMatrix * normalLocal;
        double     worldNormalLen = glm::length(normalWorld);
        if (worldNormalLen > 1e-12)
        {
            normalWorld /= worldNormalLen;
        }
        else
        {
            normalWorld = glm::dvec3(0.0, 0.0, 1.0);
        }

        state.setGizmoFrame(originWorld, normalWorld);
    }
}

void CadExtrudePreviewRenderer::rebuildExtrudedGeometry(float distance)
{
    cachedSurfaceVertices.clear();
    cachedOutlineVertices.clear();
    surfaceVertexCount = 0;
    outlineVertexCount = 0;

    bool      isAdd        = distance > 0.0f;
    glm::vec3 previewColor = isAdd ? glm::vec3(0.22f, 0.78f, 0.48f) : glm::vec3(0.92f, 0.30f, 0.24f);

    for (const auto& cache : faceCaches)
    {
        glm::vec3 offset = cache.getNormalLocal() * distance;

        if (isAdd)
        {
            const auto& positions = cache.getTrianglePositions();
            const auto& normals   = cache.getTriangleNormals();
            for (size_t triIdx = 0; triIdx < normals.size(); triIdx++)
            {
                glm::vec3 p0 = positions[triIdx * 3] + offset;
                glm::vec3 p1 = positions[triIdx * 3 + 1] + offset;
                glm::vec3 p2 = positions[triIdx * 3 + 2] + offset;
                glm::vec3 n  = normals[triIdx];

                cachedSurfaceVertices.push_back({ p0, n, previewColor });
                cachedSurfaceVertices.push_back({ p1, n, previewColor });
                cachedSurfaceVertices.push_back({ p2, n, previewColor });
            }
        }

        const auto& edges = cache.getBoundaryEdges();
        for (size_t edgeIdx = 0; edgeIdx < edges.size(); edgeIdx++)
        {
            const glm::vec3& pA  = edges[edgeIdx].first;
            const glm::vec3& pB  = edges[edgeIdx].second;
            glm::vec3        pA2 = pA + offset;
            glm::vec3        pB2 = pB + offset;

            if (isAdd)
            {
                glm::vec3 sideCross = glm::cross(pB - pA, offset);
                float     sideLen   = glm::length(sideCross);
                glm::vec3 sideN     = (sideLen > 1e-6f) ? (sideCross / sideLen) : cache.getNormalLocal();

                cachedSurfaceVertices.push_back({ pA, sideN, previewColor });
                cachedSurfaceVertices.push_back({ pB, sideN, previewColor });
                cachedSurfaceVertices.push_back({ pB2, sideN, previewColor });

                cachedSurfaceVertices.push_back({ pA, sideN, previewColor });
                cachedSurfaceVertices.push_back({ pB2, sideN, previewColor });
                cachedSurfaceVertices.push_back({ pA2, sideN, previewColor });
            }

            appendOutlineQuad(pA2, pB2);
            if (!isAdd)
            {
                appendOutlineQuad(pA, pB);
            }
        }

        size_t step = (edges.size() > 16) ? (edges.size() / 8) : 1;
        for (size_t edgeIdx = 0; edgeIdx < edges.size(); edgeIdx += step)
        {
            const glm::vec3& pA = edges[edgeIdx].first;
            appendOutlineQuad(pA, pA + offset);
        }
    }

    surfaceVertexCount = static_cast<uint32_t>(cachedSurfaceVertices.size());
    outlineVertexCount = static_cast<uint32_t>(cachedOutlineVertices.size());
}

void CadExtrudePreviewRenderer::render(Renderer& renderer, const ProjectSnapshot& projectSnapshot, CadExtrudePreviewState& state, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!state.isActive())
    {
        return;
    }

    const CADacomb::GUID&        assetGuid = state.getAssetGuid();
    std::optional<AssetSnapshot> assetSnap = projectSnapshot.findAsset(assetGuid);
    if (!assetSnap.has_value() || !assetSnap->isVisible())
    {
        state.clear();
        return;
    }

    if (state.getTargetRevision() != lastTargetRevision || assetSnap->getRevision() != lastAssetRevision)
    {
        std::unique_ptr<BulkViewRAII> view = assetSnap->getBulkView();
        if (!view || !view->isType<CadAsset>())
        {
            state.clear();
            return;
        }
        const CadAsset& cadAsset = view->get<CadAsset>();
        uploadedWorldTransform   = cadAsset.getWorldTransform();
        rebuildFaceCaches(cadAsset, state);
        lastTargetRevision  = state.getTargetRevision();
        lastAssetRevision   = assetSnap->getRevision();
        lastPreviewRevision = std::numeric_limits<size_t>::max();
    }

    double distance = state.getDistance();
    if (std::abs(distance) < 1e-6 || faceCaches.empty())
    {
        return;
    }

    glm::ivec2 targetRes = renderer.getColor().getResolution();
    if (targetRes.x <= 0 || targetRes.y <= 0)
    {
        return;
    }

    if (!sceneDataUbo)
    {
        initializeResources(renderer);
    }

    if (lastResolution != targetRes)
    {
        invalidatePipelines();
        lastResolution = targetRes;
    }

    if (state.getRevision() != lastPreviewRevision)
    {
        rebuildExtrudedGeometry(static_cast<float>(distance));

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

        lastPreviewRevision = state.getRevision();
    }

    if (!drawCmd || (surfaceVertexCount == 0 && outlineVertexCount == 0))
    {
        return;
    }

    sceneDataUbo->uploadToGPU(&sceneData, 1);

    bool isAdd                       = distance > 0.0;
    meshParams.params.wireframeColor = glm::vec4(0.05f, 0.35f, 0.20f, 1.0f);
    meshParams.params.wireframeMode  = 0;
    meshParams.setTransformation(uploadedWorldTransform);
    meshParamsUbo->uploadToGPU(&meshParams, 1);

    AssetOutlineParams outlineParams;
    outlineParams.lineColor    = isAdd ? glm::vec4(0.05f, 0.38f, 0.22f, 1.0f) : glm::vec4(0.95f, 0.26f, 0.20f, 1.0f);
    outlineParams.viewportSize = glm::vec2(targetRes);
    outlineParams.setTransformation(uploadedWorldTransform);
    outlineParamsUbo->uploadToGPU(&outlineParams, 1);

    ensurePipelines(renderer);

    if (isAdd && surfaceVertexCount > 0 && surfaceVertexBuffer)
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
        Vulcant::VulcantGraphicPipeline& activeOutlinePipeline = isAdd ? *outlinePipeline : *xrayOutlinePipeline;
        drawCmd->wait();
        drawCmd->startRecord();
        drawCmd->beginRendering(activeOutlinePipeline);
        drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
        drawCmd->drawIndirect(*outlineIndirectBuffer, outlineDescriptorSet.get(), outlineVertexBuffer.get());
        drawCmd->endRendering();
        drawCmd->endRecord();
        drawCmd->runAsync();
        drawCmd->wait();
    }
}
