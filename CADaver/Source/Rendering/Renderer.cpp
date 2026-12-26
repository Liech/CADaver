#include "Renderer.h"

#include "AdaptiveSdfTarget.h"
#include "AssetRenderFactory.h"
#include "AssetRenderer.h"
#include "Vulcant/Toolkit/Renderer/MeshRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Rendering/Overlay/CadExtrudePreviewRenderer.h"
#include "Rendering/Overlay/CadExtrudePreviewState.h"
#include "Rendering/Overlay/SelectionOutlineRenderer.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantUi.h"
#include "Vulcant/Interface/VulcantWindow.h"

#include <cassert>
#include <imgui.h>
#include <ImGuizmo.h>

Renderer::Renderer(Vulcant::VulcantDevice& device, Vulcant::VulcantWindow& window, const glm::ivec2& resolution)
  : device(device)
  , window(window)
  , resolution(resolution)
  , selectionOutlineRenderer(std::make_unique<SelectionOutlineRenderer>(device))
  , adaptiveSdfTarget(std::make_unique<AdaptiveSdfTarget>(device))
  , cadExtrudePreviewState(std::make_unique<CadExtrudePreviewState>())
  , cadExtrudePreviewRenderer(std::make_unique<CadExtrudePreviewRenderer>())
{
    ui = device.createUi(window, Vulcant::VulcantImageFormat::R32G32B32A32_SFLOAT, false);
    setResolution(resolution);
}

Renderer::~Renderer()
{
    renderers.clear();
    rendererTypes.clear();
    cadExtrudePreviewRenderer.reset();
    adaptiveSdfTarget.reset();
    selectionOutlineRenderer.reset();

    if (uiCmdG)
    {
        uiCmdG->wait();
    }
    if (ui)
    {
        ui.reset();
    }
    if (drawCmd)
    {
        drawCmd->wait();
    }
}

void Renderer::setResolution(const glm::ivec2& newResolution)
{
    renderers.clear();
    rendererTypes.clear();
    if (selectionOutlineRenderer)
    {
        selectionOutlineRenderer->invalidateSets();
    }
    if (adaptiveSdfTarget)
    {
        adaptiveSdfTarget->invalidatePipelines();
    }
    if (cadExtrudePreviewRenderer)
    {
        cadExtrudePreviewRenderer->invalidatePipelines();
    }
    clearRenderer.reset();
    if (drawCmd)
    {
        drawCmd->wait();
        drawCmd.reset();
    }

    if (resolution != newResolution || !colorImage)
    {
        resolution = newResolution;
        if (resolution.x > 0 && resolution.y > 0)
        {
            colorImage  = device.createImage(resolution.x, resolution.y, 1, Vulcant::VulcantImageFormat::R32G32B32A32_SFLOAT);
            normalImage = device.createImage(resolution.x, resolution.y, 1, Vulcant::VulcantImageFormat::R16G16B16A16_SFLOAT);
            depthImage  = device.createImage(resolution.x, resolution.y, 1, Vulcant::VulcantImageFormat::D32_SFLOAT);
        }
    }

    recordUiCommand();
}

void Renderer::render(const Vulcant::Toolkit::SceneData& sceneData, const ProjectSnapshot& projectSnapshot)
{
    if (adaptiveSdfTarget)
    {
        adaptiveSdfTarget->beginFrame(sceneData, projectSnapshot.getStateRevision(), resolution);
    }

    clear(projectSnapshot);

    pruneRenderers(projectSnapshot);

    for (const AssetSnapshot& assetSnapshot : projectSnapshot.getAssets(projectSnapshot.getRootNodeId(), true))
    {
        if (assetSnapshot.isVisible())
        {
            renderAsset(assetSnapshot, projectSnapshot, sceneData);
        }
    }

    if (adaptiveSdfTarget && colorImage && normalImage && depthImage)
    {
        adaptiveSdfTarget->compositeIfUsed(*colorImage, *normalImage, *depthImage);
    }

    renderSelectionOutlines(projectSnapshot, sceneData);

    if (cadExtrudePreviewRenderer && cadExtrudePreviewState)
    {
        cadExtrudePreviewRenderer->render(*this, projectSnapshot, *cadExtrudePreviewState, sceneData);
    }

    renderUi();

    assert(!BulkViewRAII::isInUse());
    assert(!SelectionViewRAII::isInUse());
}

void Renderer::renderSelectionOutlines(const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!selectionOutlineRenderer || !colorImage || resolution.x <= 0 || resolution.y <= 0)
    {
        return;
    }

    const std::vector<AssetSnapshot> selectedAssets = projectSnapshot.getSelectedAssets();
    if (selectedAssets.empty())
    {
        return;
    }

    std::vector<std::shared_ptr<AssetRenderer>> selectedRenderers;
    for (const AssetSnapshot& assetSnapshot : selectedAssets)
    {
        if (!assetSnapshot.isVisible())
        {
            continue;
        }
        auto it = renderers.find(assetSnapshot.getId());
        if (it != renderers.end() && it->second)
        {
            selectedRenderers.push_back(it->second);
        }
    }

    if (selectedRenderers.empty())
    {
        return;
    }

    selectionOutlineRenderer->ensureResources(resolution, *colorImage);
    selectionOutlineRenderer->clearMask();

    Vulcant::VulcantImage& maskImage = selectionOutlineRenderer->getMaskImage();
    for (const auto& assetRenderer : selectedRenderers)
    {
        assetRenderer->renderSelectionMask(*this, maskImage, sceneData);
    }

    selectionOutlineRenderer->applyOutline(*colorImage);
}

void Renderer::clear(const ProjectSnapshot& projectSnapshot)
{
    recordClearPass(projectSnapshot);
}

void Renderer::renderAsset(const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData)
{
    const CADacomb::GUID& assetId = assetSnapshot.getId();
    auto                  it      = renderers.find(assetId);
    if (it == renderers.end())
    {
        auto newRenderer = AssetRenderFactory::getInstance().create(assetSnapshot.getType());
        if (newRenderer)
        {
            newRenderer->setAsset(assetId);
            it                     = renderers.emplace(assetId, std::move(newRenderer)).first;
            rendererTypes[assetId] = assetSnapshot.getType();
        }
    }

    if (it != renderers.end() && it->second)
    {
        it->second->render(*this, assetSnapshot, projectSnapshot, sceneData);
    }
}

void Renderer::pruneRenderers(const ProjectSnapshot& projectSnapshot)
{
    for (auto it = renderers.begin(); it != renderers.end();)
    {
        std::optional<AssetSnapshot> activeAsset = projectSnapshot.findAsset(it->first);
        auto                         cachedIt    = rendererTypes.find(it->first);
        bool                         sameAsset   = activeAsset.has_value() && cachedIt != rendererTypes.end() && cachedIt->second == activeAsset->getType();
        if (!sameAsset)
        {
            rendererTypes.erase(it->first);
            it = renderers.erase(it);
        }
        else
        {
            it++;
        }
    }
}

void Renderer::beginUiFrame()
{
    if (ui)
    {
        ui->newFrame();
        ImGuizmo::BeginFrame();
        ImGuizmo::SetRect(0.0f, 0.0f, static_cast<float>(resolution.x), static_cast<float>(resolution.y));
    }
}

void Renderer::renderUi()
{
    if (!ui || !uiCmdG || !colorImage)
    {
        return;
    }

    Vulcant::VulcantImage& resultImage = *colorImage;

    uiCmdG->wait();
    uiCmdG->startRecord();
    ui->record(*uiCmdG, resultImage);
    uiCmdG->endRecord();
    uiCmdG->runAsync();
    uiCmdG->wait();

    window.blitImage(resultImage);
}

Vulcant::VulcantDevice& Renderer::getDevice() const
{
    return device;
}

Vulcant::VulcantImage& Renderer::getColor() const
{
    return *colorImage;
}

Vulcant::VulcantImage& Renderer::getDepth() const
{
    return *depthImage;
}

Vulcant::VulcantImage& Renderer::getNormal() const
{
    return *normalImage;
}

Vulcant::VulcantImage& Renderer::getResult() const
{
    return *colorImage;
}

AdaptiveSdfTarget& Renderer::getAdaptiveSdfTarget()
{
    return *adaptiveSdfTarget;
}

CadExtrudePreviewState& Renderer::getCadExtrudePreviewState()
{
    return *cadExtrudePreviewState;
}

void Renderer::recordClearPass(const ProjectSnapshot& projectSnapshot)
{
    if (!colorImage || !depthImage || !normalImage)
    {
        return;
    }

    if (!drawCmd)
    {
        drawCmd = device.createGraphicCommand();
    }
    else
    {
        drawCmd->wait();
    }

    if (!clearRenderer)
    {
        clearRenderer = std::make_unique<Vulcant::Toolkit::MeshRenderer>(device, resolution);
        clearRenderer->setOutputTextures(*colorImage, *depthImage, *normalImage);

        std::vector<Vulcant::Toolkit::MeshVertex> dummyVertices = {
            { glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f) },
            { glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f) },
            { glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f) }
        };
        clearRenderer->setVertices(dummyVertices);
    }

    drawCmd->startRecord();
    drawCmd->setClearColor(projectSnapshot.getPreferences().getUIPreferences().getBackgroundColor());
    clearRenderer->record(*drawCmd);
    drawCmd->endRecord();
    drawCmd->runAsync();
    drawCmd->wait();
}

void Renderer::recordUiCommand()
{
    if (uiCmdG)
    {
        uiCmdG->wait();
    }
    uiCmdG = device.createGraphicCommand();
}
