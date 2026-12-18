#include "Windows/ProjectExplorer/Cards/Resource/TextureResourceAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>

TextureResourceAssetCard::TextureResourceAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

TextureResourceAssetCard::~TextureResourceAssetCard() {}

void TextureResourceAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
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

void TextureResourceAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string TextureResourceAssetCard::getIcon() const
{
    return "TextureResource";
}

void TextureResourceAssetCard::renderCustomBody()
{
    Polyglot::Node infoRes = getGatedDatabase().execute({
      {      "type",     "GetAssetInfo" },
      {   "version",                  1 },
      { "assetGuid", getId().toString() }
    });
    if (!infoRes.contains("type") || infoRes["type"].asString() != "GetAssetInfo")
    {
        return;
    }

    size_t currentRevision = infoRes["revision"].asSize();
    if (!hasCache || currentRevision != cachedRevision)
    {
        cachedRevision = currentRevision;
        hasTexture     = false;
        textureWidth   = 0;
        textureHeight  = 0;
        previewWidth   = 0;
        previewHeight  = 0;
        previewPixels.clear();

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
        ImGui::TextDisabled("%u x %u", textureWidth, textureHeight);
    }
    else
    {
        ImGui::TextDisabled("empty");
    }
}
