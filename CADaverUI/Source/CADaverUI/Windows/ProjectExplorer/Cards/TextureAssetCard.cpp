#include "Windows/ProjectExplorer/Cards/TextureAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

TextureAssetCard::TextureAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

TextureAssetCard::~TextureAssetCard() {}

void TextureAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(getId());
        }
    }

    ImGui::Separator();
}

void TextureAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string TextureAssetCard::getIcon() const
{
    return "Texture";
}

void TextureAssetCard::renderCustomBody()
{
    Polyglot::Node infoNode = getGatedDatabase().execute({
      {      "type",     "GetAssetInfo" },
      {   "version",                  1 },
      { "assetGuid", getId().toString() }
    });
    if (!infoNode.contains("type") || infoNode["type"].asString() != "GetAssetInfo")
    {
        return;
    }

    std::string linkedGuid     = infoNode.contains("linkedTextureGuid") ? infoNode["linkedTextureGuid"].asString() : "";
    size_t      linkedRevision = infoNode.contains("linkedTextureRevision") ? infoNode["linkedTextureRevision"].asSize() : 0;

    if (!hasCache || linkedGuid != cachedSourceId || linkedRevision != cachedRevision)
    {
        cachedSourceId = linkedGuid;
        cachedRevision = linkedRevision;
        hasTexture     = false;
        textureWidth   = 0;
        textureHeight  = 0;
        previewWidth   = 0;
        previewHeight  = 0;
        previewPixels.clear();

        if (!linkedGuid.empty())
        {
            Polyglot::Node previewRes = getGatedDatabase().execute({
              {      "type", "GetTexturePreview" },
              {   "version",                   1 },
              { "assetGuid",  getId().toString() },
              {   "maxSize",                  16 }
            });
            if (previewRes.contains("type") && previewRes["type"].asString() == "GetTexturePreview" && previewRes["hasTexture"].asBool())
            {
                hasTexture    = true;
                textureWidth  = static_cast<uint32_t>(previewRes["width"].asInt());
                textureHeight = static_cast<uint32_t>(previewRes["height"].asInt());
                previewWidth  = static_cast<uint32_t>(previewRes["previewWidth"].asInt());
                previewHeight = static_cast<uint32_t>(previewRes["previewHeight"].asInt());
                previewPixels = previewRes["pixels"].isBinary() ? previewRes["pixels"].asBinary() : std::vector<uint8_t>{};
            }
        }
        hasCache = true;
    }

    if (hasTexture && previewWidth > 0 && previewHeight > 0 && previewPixels.size() >= static_cast<size_t>(previewWidth) * previewHeight * 4)
    {
        float       thumbSize = 24.0f;
        ImVec2      origin    = ImGui::GetCursorScreenPos();
        ImDrawList* drawList  = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(origin, ImVec2(origin.x + thumbSize, origin.y + thumbSize), IM_COL32(45, 45, 50, 255));

        float cellW = thumbSize / static_cast<float>(previewWidth);
        float cellH = thumbSize / static_cast<float>(previewHeight);
        for (uint32_t py = 0; py < previewHeight; ++py)
        {
            for (uint32_t px = 0; px < previewWidth; ++px)
            {
                size_t idx = (static_cast<size_t>(py) * previewWidth + px) * 4;
                ImU32  col = IM_COL32(previewPixels[idx], previewPixels[idx + 1], previewPixels[idx + 2], previewPixels[idx + 3]);
                ImVec2 p0(origin.x + static_cast<float>(px) * cellW, origin.y + static_cast<float>(py) * cellH);
                ImVec2 p1(origin.x + static_cast<float>(px + 1) * cellW, origin.y + static_cast<float>(py + 1) * cellH);
                drawList->AddRectFilled(p0, p1, col);
            }
        }
        drawList->AddRect(origin, ImVec2(origin.x + thumbSize, origin.y + thumbSize), IM_COL32(110, 115, 125, 220));
        ImGui::Dummy(ImVec2(thumbSize, thumbSize));
        ImGui::SameLine(0.0f, 6.0f);
        ImGui::AlignTextToFramePadding();
    }

    double worldW = infoNode.contains("worldWidth") ? infoNode["worldWidth"].asDouble() : 0.0;
    double worldH = infoNode.contains("worldHeight") ? infoNode["worldHeight"].asDouble() : 0.0;
    if (hasTexture)
    {
        ImGui::TextDisabled("%u x %u | %.2g x %.2g", textureWidth, textureHeight, worldW, worldH);
    }
    else
    {
        ImGui::TextDisabled("%.2g x %.2g | no texture", worldW, worldH);
    }
}
