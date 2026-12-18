#include "Snapshot/Details/TexturePreviewHelper.h"

#include "Database/Asset/Resource/TextureResource.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

void TexturePreviewHelper::populate(const TextureResource* textureResource, Polyglot::Node& target)
{
    if (!textureResource || textureResource->getTexture().isEmpty())
    {
        target["hasTexture"]    = false;
        target["width"]         = static_cast<uint32_t>(0);
        target["height"]        = static_cast<uint32_t>(0);
        target["previewWidth"]  = static_cast<uint32_t>(0);
        target["previewHeight"] = static_cast<uint32_t>(0);
        target["pixels"]        = Polyglot::Node(std::vector<uint8_t>{});
        return;
    }

    const CADacomb::Texture::Texture& tex     = textureResource->getTexture();
    uint32_t                          width   = tex.getWidth();
    uint32_t                          height  = tex.getHeight();
    const uint32_t                    maxSize = 16;

    uint32_t previewWidth  = width;
    uint32_t previewHeight = height;
    if (width > maxSize || height > maxSize)
    {
        if (width >= height)
        {
            previewWidth  = maxSize;
            previewHeight = std::max<uint32_t>(1, (height * maxSize + width / 2) / width);
        }
        else
        {
            previewHeight = maxSize;
            previewWidth  = std::max<uint32_t>(1, (width * maxSize + height / 2) / height);
        }
    }

    std::vector<uint8_t> rgbaPixels;
    rgbaPixels.reserve(static_cast<size_t>(previewWidth) * previewHeight * 4);
    for (uint32_t py = 0; py < previewHeight; ++py)
    {
        uint32_t y0 = (py * height) / previewHeight;
        uint32_t y1 = std::min(height, std::max(y0 + 1, ((py + 1) * height) / previewHeight));

        for (uint32_t px = 0; px < previewWidth; ++px)
        {
            uint32_t x0 = (px * width) / previewWidth;
            uint32_t x1 = std::min(width, std::max(x0 + 1, ((px + 1) * width) / previewWidth));

            uint64_t sumR  = 0;
            uint64_t sumG  = 0;
            uint64_t sumB  = 0;
            uint64_t sumA  = 0;
            uint64_t count = 0;
            for (uint32_t sy = y0; sy < y1; ++sy)
            {
                for (uint32_t sx = x0; sx < x1; ++sx)
                {
                    glm::u8vec4 c = tex.getPixel(sx, sy);
                    sumR += c.r;
                    sumG += c.g;
                    sumB += c.b;
                    sumA += c.a;
                    ++count;
                }
            }

            rgbaPixels.push_back(static_cast<uint8_t>(sumR / count));
            rgbaPixels.push_back(static_cast<uint8_t>(sumG / count));
            rgbaPixels.push_back(static_cast<uint8_t>(sumB / count));
            rgbaPixels.push_back(static_cast<uint8_t>(sumA / count));
        }
    }

    target["hasTexture"]    = true;
    target["width"]         = width;
    target["height"]        = height;
    target["previewWidth"]  = previewWidth;
    target["previewHeight"] = previewHeight;
    target["pixels"]        = Polyglot::Node(std::move(rgbaPixels));
}
