#include "Rendering/Overlay/SelectionOutlineRenderer.h"

#include "Selection/SelectionMaskClear_comp.h"
#include "Selection/SelectionOutline_comp.h"
#include "Vulcant/Interface/VulcantComputeCommand.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Resource/VulcantImageFormat.h"
#include "Vulcant/Interface/Resource/VulcantImageUsage.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"
#include "Vulcant/Interface/Resource/VulcantResourceLayout.h"
#include "Vulcant/Interface/Resource/VulcantSet.h"
#include "Vulcant/Interface/VulcantShader.h"

#include <cstdint>
#include <vector>

SelectionOutlineRenderer::SelectionOutlineRenderer(Vulcant::VulcantDevice& deviceInput)
  : device(deviceInput)
{
}

SelectionOutlineRenderer::~SelectionOutlineRenderer()
{
    if (computeCmd)
    {
        computeCmd->wait();
        computeCmd.reset();
    }
    outlineSet.reset();
    clearSet.reset();
    outlineShader.reset();
    clearShader.reset();
    maskImage.reset();
}

void SelectionOutlineRenderer::initializeShaders()
{
    if (!clearShader)
    {
        auto clearSpirv = std::vector<uint32_t>(SelectionMaskClear_comp_spirv, SelectionMaskClear_comp_spirv + SelectionMaskClear_comp_spirv_sizeInBytes / sizeof(uint32_t));
        clearShader     = device.createShader(clearSpirv);
    }

    if (!outlineShader)
    {
        auto outlineSpirv = std::vector<uint32_t>(SelectionOutline_comp_spirv, SelectionOutline_comp_spirv + SelectionOutline_comp_spirv_sizeInBytes / sizeof(uint32_t));
        outlineShader     = device.createShader(outlineSpirv);
    }

    if (!computeCmd)
    {
        computeCmd = device.createComputeCommand();
    }
}

void SelectionOutlineRenderer::rebuildSets(Vulcant::VulcantImage& colorImage)
{
    if (computeCmd)
    {
        computeCmd->wait();
    }

    maskImage->setUsage(Vulcant::VulcantImageUsage::WriteAndRead);
    colorImage.setUsage(Vulcant::VulcantImageUsage::WriteAndRead);

    std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> clearSets;
    clearSets.push_back({ maskImage->asResource() });
    clearSet = device.createSet(clearSets, *clearShader);

    std::vector<std::vector<std::shared_ptr<Vulcant::VulcantResource>>> outlineSets;
    outlineSets.push_back({ maskImage->asResource(), colorImage.asResource() });
    outlineSet = device.createSet(outlineSets, *outlineShader);

    lastColorImage = &colorImage;
}

void SelectionOutlineRenderer::ensureResources(const glm::ivec2& resolution, Vulcant::VulcantImage& colorImage)
{
    if (resolution.x <= 0 || resolution.y <= 0)
    {
        return;
    }

    initializeShaders();

    bool resolutionChanged = (resolution != lastResolution) || !maskImage;
    if (resolutionChanged)
    {
        if (computeCmd)
        {
            computeCmd->wait();
        }
        outlineSet.reset();
        clearSet.reset();
        maskImage      = device.createImage(resolution.x, resolution.y, 1, Vulcant::VulcantImageFormat::R32G32B32A32_SFLOAT);
        lastResolution = resolution;
        lastColorImage = nullptr;
    }

    if (lastColorImage != &colorImage || !clearSet || !outlineSet)
    {
        rebuildSets(colorImage);
    }
}

void SelectionOutlineRenderer::invalidateSets()
{
    if (computeCmd)
    {
        computeCmd->wait();
    }
    outlineSet.reset();
    clearSet.reset();
    lastColorImage = nullptr;
}

void SelectionOutlineRenderer::clearMask()
{
    if (!maskImage || !computeCmd || !clearSet || !clearShader)
    {
        return;
    }

    glm::ivec3 groupCount((lastResolution.x + 7) / 8, (lastResolution.y + 7) / 8, 1);

    computeCmd->wait();
    computeCmd->startRecord();
    computeCmd->addBarrier(*maskImage, Vulcant::VulcantResourceLayout::General);
    computeCmd->add(groupCount, *clearSet, *clearShader);
    computeCmd->addBarrier(*maskImage, Vulcant::VulcantResourceLayout::TransferSrc);
    computeCmd->endRecord();
    computeCmd->runSync();
}

void SelectionOutlineRenderer::applyOutline(Vulcant::VulcantImage& colorImage)
{
    if (!maskImage || !computeCmd || !outlineSet || !outlineShader)
    {
        return;
    }

    glm::ivec3 groupCount((lastResolution.x + 7) / 8, (lastResolution.y + 7) / 8, 1);

    computeCmd->wait();
    computeCmd->startRecord();
    computeCmd->addBarrier(*maskImage, Vulcant::VulcantResourceLayout::General);
    computeCmd->addBarrier(colorImage, Vulcant::VulcantResourceLayout::General);
    computeCmd->add(groupCount, *outlineSet, *outlineShader);
    computeCmd->addBarrier(colorImage, Vulcant::VulcantResourceLayout::TransferSrc);
    computeCmd->endRecord();
    computeCmd->runSync();
}

Vulcant::VulcantImage& SelectionOutlineRenderer::getMaskImage() const
{
    return *maskImage;
}
