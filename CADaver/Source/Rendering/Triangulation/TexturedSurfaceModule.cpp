#include "Rendering/Triangulation/TexturedSurfaceModule.h"

#include "CADacombRender/Texture/TextureImageConverter.h"
#include "Resources/Texture/TextureResource.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Triangulation/Attributes/UVResource.h"
#include "Triangulation/Triangulation_Textured_frag.h"
#include "Vulcant/Interface/Resource/VulcantBuffer.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/Resource/VulcantImage.h"
#include "Vulcant/Interface/Resource/VulcantImageUsage.h"
#include "Vulcant/Interface/Resource/VulcantResource.h"

#include <algorithm>
#include <glm/glm.hpp>
#include <vector>

TexturedSurfaceModule::TexturedSurfaceModule() {}

TexturedSurfaceModule::~TexturedSurfaceModule() {}

std::string TexturedSurfaceModule::getModuleKey() const
{
    return "Texture";
}

std::vector<uint32_t> TexturedSurfaceModule::getFragmentSpirv() const
{
    return std::vector<uint32_t>(Triangulation_Textured_frag_spirv, Triangulation_Textured_frag_spirv + Triangulation_Textured_frag_spirv_sizeInBytes / sizeof(uint32_t));
}

bool TexturedSurfaceModule::isCompatible(const std::string& resourceType) const
{
    return resourceType == "TextureResource";
}

void TexturedSurfaceModule::setTextureResource(std::shared_ptr<const TextureResource> resource)
{
    textureResource = std::move(resource);
}

void TexturedSurfaceModule::setUVResource(std::shared_ptr<const UVResource> resource)
{
    uvResource = std::move(resource);
}

bool TexturedSurfaceModule::consumeResourcesChanged()
{
    bool changed     = resourcesChanged;
    resourcesChanged = false;
    return changed;
}

void TexturedSurfaceModule::update(Vulcant::VulcantDevice& device, const TriangulationAsset& asset, const Asset*)
{
    if (!textureResource || textureResource->getTexture().isEmpty() || !uvResource || uvResource->getUVs().getCornerCount() == 0)
    {
        return;
    }

    if (uvBuffer && textureImage && lastTextureGuid == textureResource->getId() && lastTextureRevision == textureResource->getRevision() && lastUvResourceGuid == uvResource->getId() &&
        lastUvResourceRevision == uvResource->getRevision() && lastAssetRevision == asset.getRevision())
    {
        return;
    }

    size_t                 requiredCorners = std::max<size_t>(asset.getTriangulation().indices.size(), 3);
    const auto&            rawUVs          = uvResource->getUVs().getAllUVs();
    std::vector<glm::vec2> gpuUVs(requiredCorners, glm::vec2(0.0f, 0.0f));
    size_t                 copyCount = std::min(rawUVs.size(), requiredCorners);
    for (size_t i = 0; i < copyCount; i++)
    {
        gpuUVs[i] = glm::vec2(static_cast<float>(rawUVs[i].x), static_cast<float>(rawUVs[i].y));
    }

    if (!uvBuffer || gpuUVs.size() > uvCapacity)
    {
        uvCapacity = gpuUVs.size();
        uvBuffer   = device.createBuffer(uvCapacity, sizeof(glm::vec2), false);
    }
    uvBuffer->uploadToGPU(gpuUVs.data(), gpuUVs.size(), 0);

    textureImage = CADacombRender::TextureImageConverter::toVulcantImage(device, textureResource->getTexture(), Vulcant::VulcantImageUsage::SampleOnly);

    lastTextureGuid        = textureResource->getId();
    lastTextureRevision    = textureResource->getRevision();
    lastUvResourceGuid     = uvResource->getId();
    lastUvResourceRevision = uvResource->getRevision();
    lastAssetRevision      = asset.getRevision();
    resourcesChanged       = true;
}

std::vector<std::shared_ptr<Vulcant::VulcantResource>> TexturedSurfaceModule::getSet1Resources() const
{
    if (!uvBuffer || !textureImage)
    {
        return {};
    }
    return { std::shared_ptr<Vulcant::VulcantResource>(uvBuffer->asResource()), std::shared_ptr<Vulcant::VulcantResource>(textureImage->asResource()) };
}
