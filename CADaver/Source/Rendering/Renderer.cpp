#include "Renderer.h"

#include "AdaptiveSdfTarget.h"
#include "AssetRenderFactory.h"
#include "AssetRenderer.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADaverClient/Workspace/Preferences/Preferences.h"
#include "CADaverClient/Workspace/Selection/Selection.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/LockedAssetMetadata.h"
#include "Core/Execution/ProjectReadView.h"
#include "Rendering/Overlay/CadExtrudePreviewRenderer.h"
#include "Rendering/Overlay/CadExtrudePreviewState.h"
#include "Rendering/Overlay/SelectionOutlineRenderer.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantUi.h"
#include "Vulcant/Interface/VulcantWindow.h"
#include "Vulcant/Toolkit/Renderer/MeshRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"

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

void Renderer::render(const Vulcant::Toolkit::SceneData& sceneData, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences)
{
    if (adaptiveSdfTarget)
    {
        adaptiveSdfTarget->beginFrame(sceneData, readView.getStateRevision(), resolution);
    }

    clear(preferences);

    pruneRenderers(readView);

    const Project&                                          project = readView.getProject();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph   = project.getSceneGraph().lock();
    if (graph)
    {
        for (const CADacomb::GUID& assetId : graph->getAssets(project.getRootAssetId(), true))
        {
            if (const Asset* asset = readView.tryGetAsset(assetId))
            {
                if (asset->getVisible())
                {
                    renderAsset(assetId, asset->getType(), readView, selection, preferences, sceneData);
                }
            }
            else if (const LockedAssetMetadata* meta = readView.findLockedMetadata(assetId))
            {
                if (meta->isVisible())
                {
                    renderAsset(assetId, meta->getType(), readView, selection, preferences, sceneData);
                }
            }
        }
    }

    if (adaptiveSdfTarget && colorImage && normalImage && depthImage)
    {
        adaptiveSdfTarget->compositeIfUsed(*colorImage, *normalImage, *depthImage);
    }

    renderSelectionOutlines(readView, selection, sceneData);

    if (cadExtrudePreviewRenderer && cadExtrudePreviewState)
    {
        cadExtrudePreviewRenderer->render(*this, readView, *cadExtrudePreviewState, sceneData);
    }

    renderUi();
}

void Renderer::renderSelectionOutlines(const ProjectReadView& readView, const Selection& selection, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!selectionOutlineRenderer || !colorImage || resolution.x <= 0 || resolution.y <= 0)
    {
        return;
    }

    const std::vector<SelectionEntry> selectedEntries = selection.getEntries();
    if (selectedEntries.empty())
    {
        return;
    }

    std::vector<std::shared_ptr<AssetRenderer>> selectedRenderers;
    for (const SelectionEntry& entry : selectedEntries)
    {
        const CADacomb::GUID& assetId = entry.getTargetGuid();
        const Asset*          asset   = readView.tryGetAsset(assetId);
        bool                  visible = asset ? asset->getVisible() : false;
        if (!asset)
        {
            if (const LockedAssetMetadata* meta = readView.findLockedMetadata(assetId))
            {
                visible = meta->isVisible();
            }
        }
        if (!visible)
        {
            continue;
        }
        auto it = renderers.find(assetId);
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

void Renderer::clear(const Preferences& preferences)
{
    recordClearPass(preferences);
}

void Renderer::renderAsset(const CADacomb::GUID&              assetId,
                           const std::string&                 assetType,
                           const ProjectReadView&             readView,
                           const Selection&                   selection,
                           const Preferences&                 preferences,
                           const Vulcant::Toolkit::SceneData& sceneData)
{
    auto it = renderers.find(assetId);
    if (it == renderers.end())
    {
        auto newRenderer = AssetRenderFactory::getInstance().create(assetType);
        if (newRenderer)
        {
            newRenderer->setAsset(assetId);
            it                     = renderers.emplace(assetId, std::move(newRenderer)).first;
            rendererTypes[assetId] = assetType;
        }
    }

    if (it != renderers.end() && it->second)
    {
        it->second->render(*this, readView, selection, preferences, sceneData);
    }
}

void Renderer::pruneRenderers(const ProjectReadView& readView)
{
    for (auto it = renderers.begin(); it != renderers.end();)
    {
        std::string activeType;
        if (const Asset* asset = readView.tryGetAsset(it->first))
        {
            activeType = asset->getType();
        }
        else if (const LockedAssetMetadata* meta = readView.findLockedMetadata(it->first))
        {
            activeType = meta->getType();
        }

        auto cachedIt  = rendererTypes.find(it->first);
        bool sameAsset = !activeType.empty() && cachedIt != rendererTypes.end() && cachedIt->second == activeType;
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

void Renderer::recordClearPass(const Preferences& preferences)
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
    drawCmd->setClearColor(preferences.getUIPreferences().getBackgroundColor());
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
