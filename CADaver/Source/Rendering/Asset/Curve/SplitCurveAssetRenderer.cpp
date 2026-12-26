#include "Rendering/Asset/Curve/SplitCurveAssetRenderer.h"

#include "Cad/CadOutline_frag.h"
#include "Cad/CadOutline_vert.h"
#include "CADacomb/Geometry/CAD/Curve/CurveSplitter.h"
#include "CADacomb/Geometry/CAD/Curve/SplineSampler.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Geometry/Curve/CurveAsset.h"
#include "Geometry/Curve/SplitCurveAsset.h"
#include "Rendering/Renderer.h"
#include "Resources/Gradient/GradientAsset.h"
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

#include <algorithm>
#include <unordered_set>

namespace
{
    CADacomb::GUID findLinkedCurveSourceId(const ProjectSnapshot& snapshot, const CADacomb::GUID& nodeId)
    {
        std::optional<AssetSnapshot> nodeSnap = snapshot.findAsset(nodeId);
        if (!nodeSnap.has_value())
        {
            return CADacomb::GUID();
        }
        for (const ConnectionSnapshot& conn : snapshot.getConnections())
        {
            if (conn.getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
            {
                continue;
            }
            CADacomb::GUID myPortId;
            CADacomb::GUID otherNodeId;
            if (conn.getParentNodeId() == nodeId)
            {
                myPortId    = conn.getParentPortId();
                otherNodeId = conn.getChildNodeId();
            }
            else if (conn.getChildNodeId() == nodeId)
            {
                myPortId    = conn.getChildPortId();
                otherNodeId = conn.getParentNodeId();
            }
            else
            {
                continue;
            }
            std::optional<PortSnapshot> myPort = nodeSnap->findPort(myPortId);
            if (myPort.has_value() && myPort->getType() == "Curve" && myPort->getGender() == CADacomb::SceneGraph::PortGender::Female)
            {
                return otherNodeId;
            }
        }
        return CADacomb::GUID();
    }

    CADacomb::GUID findLinkedGradientId(const ProjectSnapshot& snapshot, const CADacomb::GUID& nodeId)
    {
        std::optional<AssetSnapshot> nodeSnap = snapshot.findAsset(nodeId);
        if (!nodeSnap.has_value())
        {
            return CADacomb::GUID();
        }
        for (const ConnectionSnapshot& conn : snapshot.getConnections())
        {
            if (conn.getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
            {
                continue;
            }
            CADacomb::GUID myPortId;
            CADacomb::GUID otherNodeId;
            if (conn.getParentNodeId() == nodeId)
            {
                myPortId    = conn.getParentPortId();
                otherNodeId = conn.getChildNodeId();
            }
            else if (conn.getChildNodeId() == nodeId)
            {
                myPortId    = conn.getChildPortId();
                otherNodeId = conn.getParentNodeId();
            }
            else
            {
                continue;
            }
            std::optional<PortSnapshot> myPort = nodeSnap->findPort(myPortId);
            if (myPort.has_value() && myPort->getType() == "Gradient")
            {
                return otherNodeId;
            }
        }
        return CADacomb::GUID();
    }

    std::vector<CADacomb::CAD::SplineSampler> evaluateSplitCurves(const ProjectSnapshot&           snapshot,
                                                                  const CADacomb::GUID&            nodeId,
                                                                  std::unordered_set<std::string>& visited)
    {
        if (!visited.insert(nodeId.toString()).second)
        {
            return {};
        }

        CADacomb::GUID sourceId = findLinkedCurveSourceId(snapshot, nodeId);
        if (sourceId.isEmpty())
        {
            return {};
        }

        std::vector<CADacomb::CAD::SplineSampler> inputCurves;
        std::optional<AssetSnapshot>              sourceSnap = snapshot.findAsset(sourceId);
        if (!sourceSnap.has_value())
        {
            return {};
        }

        if (sourceSnap->getType() == "SplitCurve")
        {
            inputCurves = evaluateSplitCurves(snapshot, sourceId, visited);
        }
        else
        {
            std::unique_ptr<BulkViewRAII> sourceView = sourceSnap->getBulkView();
            if (sourceView && sourceView->isType<CurveAsset>())
            {
                const CurveAsset& curveAsset = sourceView->get<CurveAsset>();
                if (curveAsset.getSampler().getLength() > 1e-12)
                {
                    inputCurves.push_back(curveAsset.getSampler());
                }
            }
        }

        if (inputCurves.empty())
        {
            return {};
        }

        std::optional<AssetSnapshot> splitSnap = snapshot.findAsset(nodeId);
        if (!splitSnap.has_value())
        {
            return {};
        }
        std::unique_ptr<BulkViewRAII> splitView = splitSnap->getBulkView();
        if (!splitView || !splitView->isType<SplitCurveAsset>())
        {
            return {};
        }
        const SplitCurveAsset& splitAsset = splitView->get<SplitCurveAsset>();

        CADacomb::GUID                gradId = findLinkedGradientId(snapshot, nodeId);
        std::unique_ptr<BulkViewRAII> gradView;
        if (!gradId.isEmpty())
        {
            std::optional<AssetSnapshot> gradSnap = snapshot.findAsset(gradId);
            if (gradSnap.has_value())
            {
                gradView = gradSnap->getBulkView();
                if (gradView && !gradView->isType<GradientAsset>())
                {
                    gradView.reset();
                }
            }
        }

        std::vector<CADacomb::CAD::SplineSampler> outputCurves;
        for (const CADacomb::CAD::SplineSampler& sampler : inputCurves)
        {
            std::vector<CADacomb::CAD::SplineSampler> split;
            if (splitAsset.getSplitMode() == CADacomb::CAD::CurveSplitMode::FixedCount)
            {
                if (gradView)
                {
                    split = CADacomb::CAD::CurveSplitter::splitByCount(sampler, splitAsset.getCount(), gradView->get<GradientAsset>().getGradient());
                }
                else
                {
                    split = CADacomb::CAD::CurveSplitter::splitByCount(sampler, splitAsset.getCount());
                }
            }
            else
            {
                if (gradView)
                {
                    split = CADacomb::CAD::CurveSplitter::splitByDistance(sampler, splitAsset.getDistance(), gradView->get<GradientAsset>().getGradient());
                }
                else
                {
                    split = CADacomb::CAD::CurveSplitter::splitByDistance(sampler, splitAsset.getDistance());
                }
            }
            for (CADacomb::CAD::SplineSampler& sub : split)
            {
                outputCurves.push_back(std::move(sub));
            }
        }
        return outputCurves;
    }

    glm::dmat4 resolveSplitCurveWorldTransform(const ProjectSnapshot& snapshot, const CADacomb::GUID& nodeId)
    {
        std::unordered_set<std::string> visited;
        CADacomb::GUID                  current = nodeId;
        while (!current.isEmpty() && visited.insert(current.toString()).second)
        {
            CADacomb::GUID next = findLinkedCurveSourceId(snapshot, current);
            if (next.isEmpty())
            {
                break;
            }
            std::optional<AssetSnapshot> nextSnap = snapshot.findAsset(next);
            if (!nextSnap.has_value())
            {
                break;
            }
            if (nextSnap->getType() == "SplitCurve")
            {
                current = next;
            }
            else
            {
                std::unique_ptr<BulkViewRAII> view = nextSnap->getBulkView();
                if (view)
                {
                    return view->get().getWorldTransform();
                }
                break;
            }
        }
        std::optional<AssetSnapshot> selfSnap = snapshot.findAsset(nodeId);
        if (selfSnap.has_value())
        {
            std::unique_ptr<BulkViewRAII> selfView = selfSnap->getBulkView();
            if (selfView)
            {
                return selfView->get().getWorldTransform();
            }
        }
        return glm::dmat4(1.0);
    }
}

SplitCurveAssetRenderer::SplitCurveAssetRenderer() {}

SplitCurveAssetRenderer::~SplitCurveAssetRenderer()
{
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }
    invalidatePipeline();
}

void SplitCurveAssetRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId = newAssetId;
    dirty   = true;
}

void SplitCurveAssetRenderer::initializeResources(Renderer& renderer)
{
    Vulcant::VulcantDevice& device = renderer.getDevice();
    sceneDataUbo                   = device.createUniform(1, sizeof(Vulcant::Toolkit::SceneData));
    evenOutlineParamsUbo           = device.createUniform(1, sizeof(AssetOutlineParams));
    oddOutlineParamsUbo            = device.createUniform(1, sizeof(AssetOutlineParams));
    evenIndirectBuffer             = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);
    oddIndirectBuffer              = device.createIndirectBuffer(1, sizeof(uint32_t) * 4);

    auto oVertSpirv   = std::vector<uint32_t>(CadOutline_vert_spirv, CadOutline_vert_spirv + CadOutline_vert_spirv_sizeInBytes / sizeof(uint32_t));
    auto oFragSpirv   = std::vector<uint32_t>(CadOutline_frag_spirv, CadOutline_frag_spirv + CadOutline_frag_spirv_sizeInBytes / sizeof(uint32_t));
    outlineVertShader = device.createShader(oVertSpirv);
    outlineFragShader = device.createShader(oFragSpirv);

    drawCmd = device.createGraphicCommand();
}

void SplitCurveAssetRenderer::ensurePipeline(Renderer& renderer)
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

    if (!evenDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), evenOutlineParamsUbo->asResource() });
        evenDescriptorSet = device.createSet(sets, *outlineFragShader);
    }

    if (!oddDescriptorSet)
    {
        std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> sets;
        sets.push_back({ sceneDataUbo->asResource(), oddOutlineParamsUbo->asResource() });
        oddDescriptorSet = device.createSet(sets, *outlineFragShader);
    }
}

void SplitCurveAssetRenderer::invalidatePipeline()
{
    evenDescriptorSet.reset();
    oddDescriptorSet.reset();
    outlinePipeline.reset();
}

void SplitCurveAssetRenderer::appendOutlineQuad(std::vector<Vulcant::Toolkit::MeshVertex>& target, const glm::vec3& p0, const glm::vec3& p1)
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

void SplitCurveAssetRenderer::rebuildGeometry(const ProjectSnapshot& projectSnapshot)
{
    evenVertices.clear();
    oddVertices.clear();
    evenCount = 0;
    oddCount  = 0;

    if (assetId.isEmpty())
    {
        return;
    }

    std::unordered_set<std::string>           visited;
    std::vector<CADacomb::CAD::SplineSampler> curves = evaluateSplitCurves(projectSnapshot, assetId, visited);
    for (size_t c = 0; c < curves.size(); c++)
    {
        std::vector<Vulcant::Toolkit::MeshVertex>& target = (c % 2 == 0) ? evenVertices : oddVertices;
        const std::vector<glm::dvec3>&             pts    = curves[c].getPositions();
        for (size_t i = 0; i + 1 < pts.size(); i++)
        {
            appendOutlineQuad(target, glm::vec3(pts[i]), glm::vec3(pts[i + 1]));
        }

        double segLen = curves[c].getLength();
        if (segLen > 1e-6)
        {
            float      tickHalf = static_cast<float>(std::clamp(segLen * 0.12, 0.02, 0.25));
            glm::dmat4 startTf  = curves[c].getTransform(0.0, 0.0);
            glm::vec3  origin   = glm::vec3(startTf[3]);
            glm::vec3  normal   = glm::vec3(startTf[0]);
            appendOutlineQuad(oddVertices, origin - normal * tickHalf, origin + normal * tickHalf);
        }
    }

    evenCount = static_cast<uint32_t>(evenVertices.size());
    oddCount  = static_cast<uint32_t>(oddVertices.size());
}

void SplitCurveAssetRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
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
        dirty = true;
    }

    if (lastResolution != targetRes)
    {
        invalidatePipeline();
        lastResolution = targetRes;
    }

    size_t signature = projectSnapshot.getStateRevision();

    if (dirty || signature != lastSignature)
    {
        if (drawCmd)
        {
            drawCmd->wait();
        }

        rebuildGeometry(projectSnapshot);
        uploadedWorldTransform = resolveSplitCurveWorldTransform(projectSnapshot, assetId);
        if (evenCount > 0)
        {
            evenVertexBuffer = renderer.getDevice().createVertexBuffer(evenCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
            evenVertexBuffer->uploadToGPU(evenVertices.data(), evenCount, 0);
            uint32_t indirectCmd[4] = { evenCount, 1u, 0u, 0u };
            evenIndirectBuffer->uploadToGPU(indirectCmd, 1);
        }
        else
        {
            evenVertexBuffer.reset();
        }

        if (oddCount > 0)
        {
            oddVertexBuffer = renderer.getDevice().createVertexBuffer(oddCount, sizeof(Vulcant::Toolkit::MeshVertex), false);
            oddVertexBuffer->uploadToGPU(oddVertices.data(), oddCount, 0);
            uint32_t indirectCmd[4] = { oddCount, 1u, 0u, 0u };
            oddIndirectBuffer->uploadToGPU(indirectCmd, 1);
        }
        else
        {
            oddVertexBuffer.reset();
        }

        dirty         = false;
        lastSignature = signature;
    }

    if ((evenCount == 0 && oddCount == 0) || !drawCmd)
    {
        return;
    }

    bool      isSelected = assetSnapshot.isSelected();
    glm::vec3 evenColor  = isSelected ? glm::vec3(1.0f, 0.85f, 0.25f) : glm::vec3(0.20f, 0.85f, 1.0f);
    glm::vec3 oddColor   = isSelected ? glm::vec3(1.0f, 0.45f, 0.12f) : glm::vec3(1.0f, 0.65f, 0.15f);

    AssetOutlineParams evenParams;
    evenParams.lineColor    = glm::vec4(evenColor, 1.0f);
    evenParams.viewportSize = glm::vec2(targetRes);
    evenParams.setTransformation(uploadedWorldTransform);

    AssetOutlineParams oddParams;
    oddParams.lineColor    = glm::vec4(oddColor, 1.0f);
    oddParams.viewportSize = glm::vec2(targetRes);
    oddParams.setTransformation(uploadedWorldTransform);

    sceneDataUbo->uploadToGPU(&sceneData, 1);
    evenOutlineParamsUbo->uploadToGPU(&evenParams, 1);
    oddOutlineParamsUbo->uploadToGPU(&oddParams, 1);

    ensurePipeline(renderer);

    drawCmd->wait();
    drawCmd->startRecord();
    drawCmd->beginRendering(*outlinePipeline);
    drawCmd->setViewportAndScissor(glm::uvec2(targetRes.x, targetRes.y));
    if (evenCount > 0 && evenVertexBuffer)
    {
        drawCmd->drawIndirect(*evenIndirectBuffer, evenDescriptorSet.get(), evenVertexBuffer.get());
    }
    if (oddCount > 0 && oddVertexBuffer)
    {
        drawCmd->drawIndirect(*oddIndirectBuffer, oddDescriptorSet.get(), oddVertexBuffer.get());
    }
    drawCmd->endRendering();
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}
