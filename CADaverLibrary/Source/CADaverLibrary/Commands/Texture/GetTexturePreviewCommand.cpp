#include "Commands/Texture/GetTexturePreviewCommand.h"

#include "Database/Asset/Resource/TextureResource.h"
#include "Database/Asset/TextureAsset.h"
#include "Database/Database.h"
#include "Database/Project.h"

#include <algorithm>
#include <cstdint>

GetTexturePreviewCommand::GetTexturePreviewCommand() {}

GetTexturePreviewCommand::~GetTexturePreviewCommand() {}

std::string GetTexturePreviewCommand::getType() const
{
    return "GetTexturePreview";
}

int GetTexturePreviewCommand::getVersion() const
{
    return 1;
}

std::string GetTexturePreviewCommand::getDescription() const
{
    return "Command: GetTexturePreview\n"
           "Version: 1\n"
           "Purpose: Returns a downsampled RGBA thumbnail for a TextureResource or linked TextureAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetTexturePreview\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"maxSize\": <uint> (optional, default 16, range 1..32)\n"
           "}";
}

void GetTexturePreviewCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    if (node.contains("maxSize"))
    {
        int requested = node["maxSize"].asInt();
        maxSize       = static_cast<uint32_t>(std::clamp(requested, 1, 32));
    }
    if (node.contains("knownSourceGuid") && node.contains("knownRevision"))
    {
        knownSourceGuid = CADacomb::GUID(node["knownSourceGuid"].asString());
        knownRevision   = static_cast<size_t>(node["knownRevision"].asInt());
        hasKnownState   = true;
    }
}

Polyglot::Node GetTexturePreviewCommand::execute(Database& database)
{
    std::shared_ptr<Asset> foundAsset = database.getProject().getAsset(assetGuid);
    if (!foundAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    std::shared_ptr<const TextureResource> textureResource = std::dynamic_pointer_cast<const TextureResource>(foundAsset);
    if (!textureResource)
    {
        std::shared_ptr<const TextureAsset> textureAsset = std::dynamic_pointer_cast<const TextureAsset>(foundAsset);
        if (!textureAsset)
        {
            return createErrorResponse("InvalidAssetType", "Asset is not a TextureResource or TextureAsset");
        }

        textureResource = database.getProject().getLinkedTexture(assetGuid);
    }

    if (!textureResource || textureResource->getTexture().isEmpty())
    {
        return createResponse({
          {    "hasTexture",                                  false },
          {     "unchanged",                                  false },
          {    "sourceGuid",                                     "" },
          {      "revision",                                      0 },
          {         "width",                                      0 },
          {        "height",                                      0 },
          {  "previewWidth",                                      0 },
          { "previewHeight",                                      0 },
          {        "pixels", Polyglot::Node(std::vector<uint8_t>{}) }
        });
    }

    if (hasKnownState && textureResource->getId() == knownSourceGuid && textureResource->getRevision() == knownRevision)
    {
        return createResponse({
          { "hasTexture",                                true },
          {  "unchanged",                                true },
          { "sourceGuid", textureResource->getId().toString() },
          {   "revision",      textureResource->getRevision() }
        });
    }

    const CADacomb::Texture::Texture& tex    = textureResource->getTexture();
    uint32_t                          width  = tex.getWidth();
    uint32_t                          height = tex.getHeight();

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
        uint32_t y1 = std::max(y0 + 1, ((py + 1) * height) / previewHeight);
        y1          = std::min(y1, height);

        for (uint32_t px = 0; px < previewWidth; ++px)
        {
            uint32_t x0 = (px * width) / previewWidth;
            uint32_t x1 = std::max(x0 + 1, ((px + 1) * width) / previewWidth);
            x1          = std::min(x1, width);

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

    return createResponse({
      {    "hasTexture",                                true },
      {     "unchanged",                               false },
      {    "sourceGuid", textureResource->getId().toString() },
      {      "revision",      textureResource->getRevision() },
      {         "width",                               width },
      {        "height",                              height },
      {  "previewWidth",                        previewWidth },
      { "previewHeight",                       previewHeight },
      {        "pixels",          Polyglot::Node(rgbaPixels) }
    });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetTexturePreviewCommand/DownsamplesTextureResource")
{
    Database database;
    auto     res = std::make_shared<TextureResource>();
    res->setTexture(std::make_shared<CADacomb::Texture::Texture>(32, 16, glm::u8vec4(200, 100, 50, 255)));
    database.getProject().addAsset(res);

    GetTexturePreviewCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", res->getId().toString() },
      {   "maxSize",                       8 }
    }));

    Polyglot::Node result = cmd.execute(database);
    CHECK(result["type"].asString() == "GetTexturePreview");
    CHECK(result["hasTexture"].asBool() == true);
    CHECK(result["width"].asInt() == 32);
    CHECK(result["height"].asInt() == 16);
    CHECK(result["previewWidth"].asInt() == 8);
    CHECK(result["previewHeight"].asInt() == 4);
    REQUIRE(result["pixels"].isBinary());
    const std::vector<uint8_t>& pixels = result["pixels"].asBinary();
    REQUIRE(pixels.size() == 32 * 4);
    CHECK(pixels[0] == 200);
    CHECK(pixels[1] == 100);
    CHECK(pixels[2] == 50);
    CHECK(pixels[3] == 255);
}
#endif
