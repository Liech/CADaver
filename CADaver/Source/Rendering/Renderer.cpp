#define CADAVER_ALLOW_GATED_GET

#include "Renderer.h"

#include "AssetRenderFactory.h"
#include "AssetRenderer.h"
#include "Database/Asset.h"
#include "Database/Preferences/Preferences.h"
#include "Database/Preferences/RenderPreferences.h"
#include "Database/Preferences/UIPreferences.h"
#include "Database/Selection/Selection.h"
#include "Execution/GatedDatabase.h"
#include "Rendering/Overlay/CadExtrudePreviewRenderer.h"
#include "Rendering/Overlay/CadExtrudePreviewState.h"
#include "Rendering/Overlay/SelectionOutlineRenderer.h"
#include "Vulcant/Interface/Graphic/VulcantGraphicCommand.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantUi.h"
#include "Vulcant/Interface/VulcantWindow.h"

#include <imgui.h>

#include <ImGuizmo.h>
#include <set>

Renderer::Renderer(Vulcant::VulcantDevice& device, Vulcant::VulcantWindow& window, const glm::ivec2& resolution, GatedDatabase& gatedDatabase)
  : device(device)
  , window(window)
  , resolution(resolution)
  , gatedDatabase(gatedDatabase)
  , selectionOutlineRenderer(std::make_unique<SelectionOutlineRenderer>(device))
  , cadExtrudePreviewState(std::make_unique<CadExtrudePreviewState>())
  , cadExtrudePreviewRenderer(std::make_unique<CadExtrudePreviewRenderer>())
{
    ui = device.createUi(window, Vulcant::VulcantImageFormat::R32G32B32A32_SFLOAT, false);
    setResolution(resolution);
}

Renderer::~Renderer()
{
    renderers.clear();
    rendererAssets.clear();
    cadExtrudePreviewRenderer.reset();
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
    rendererAssets.clear();
    if (selectionOutlineRenderer)
    {
        selectionOutlineRenderer->invalidateSets();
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

void Renderer::render(const Vulcant::Toolkit::SceneData& sceneData)
{
    clear();

    const auto& project = gatedDatabase.get().getProject();
    pruneRenderers(project.getAssets());

    for (const auto& asset : project.getAssets())
    {
        if (asset && asset->getVisible())
        {
            renderAsset(asset, sceneData);
        }
    }

    renderSelectionOutlines(sceneData);

    if (cadExtrudePreviewRenderer && cadExtrudePreviewState)
    {
        cadExtrudePreviewRenderer->render(*this, project, *cadExtrudePreviewState, sceneData);
    }

    renderUi();
}

void Renderer::renderSelectionOutlines(const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!selectionOutlineRenderer || !colorImage || resolution.x <= 0 || resolution.y <= 0)
    {
        return;
    }

    const auto& selectionEntries = gatedDatabase.get().getSelection().getEntries();
    if (selectionEntries.empty())
    {
        return;
    }

    const auto&                                 project = gatedDatabase.get().getProject();
    std::vector<std::shared_ptr<AssetRenderer>> selectedRenderers;
    for (const auto& entry : selectionEntries)
    {
        const CADacomb::GUID& guid = entry.getTargetGuid();
        if (!project.hasAsset(guid))
        {
            continue;
        }
        auto asset = project.getAsset(guid);
        if (!asset || !asset->getVisible())
        {
            continue;
        }
        auto it = renderers.find(guid);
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

void Renderer::clear()
{
    recordClearPass();
}

void Renderer::renderAsset(const std::shared_ptr<const Asset>& asset, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (!asset)
    {
        return;
    }

    auto it = renderers.find(asset->getId());
    if (it == renderers.end())
    {
        auto newRenderer = AssetRenderFactory::getInstance().create(asset->getType());
        if (newRenderer)
        {
            newRenderer->setAsset(asset);
            it                             = renderers.emplace(asset->getId(), std::move(newRenderer)).first;
            rendererAssets[asset->getId()] = asset;
        }
    }

    if (it != renderers.end() && it->second)
    {
        it->second->render(*this, gatedDatabase, sceneData);
    }
}

void Renderer::pruneRenderers(const std::vector<std::shared_ptr<const Asset>>& activeAssets)
{
    std::map<CADacomb::GUID, const Asset*> activePointers;
    for (const auto& a : activeAssets)
    {
        if (a)
        {
            activePointers[a->getId()] = a.get();
        }
    }

    for (auto it = renderers.begin(); it != renderers.end();)
    {
        auto activeIt = activePointers.find(it->first);
        auto cachedIt = rendererAssets.find(it->first);
        bool samePtr  = activeIt != activePointers.end() && cachedIt != rendererAssets.end() && cachedIt->second.lock().get() == activeIt->second;
        if (!samePtr)
        {
            rendererAssets.erase(it->first);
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

glm::vec4 Renderer::getClearColor() const
{
    Polyglot::Node response = gatedDatabase.execute({
      {    "type", "GetUIPreferences" },
      { "version",                  1 }
    });
    UIPreferences  uiPreferences;
    if (response.contains("preferences"))
    {
        uiPreferences.fromNode(response["preferences"]);
    }
    return uiPreferences.getBackgroundColor();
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

const Project& Renderer::getProject() const
{
    return gatedDatabase.get().getProject();
}

const Selection& Renderer::getSelection() const
{
    return gatedDatabase.get().getSelection();
}

CadExtrudePreviewState& Renderer::getCadExtrudePreviewState()
{
    return *cadExtrudePreviewState;
}

void Renderer::recordClearPass()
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
    drawCmd->setClearColor(getClearColor());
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
