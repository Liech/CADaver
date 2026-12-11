#include "Windows/ProjectExplorer/Cards/Resource/TextureResourceAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

TextureResourceAssetCard::TextureResourceAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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
    nlohmann::json previewCmd = {
        {      "type", "GetTexturePreview" },
        {   "version",                   1 },
        { "assetGuid",  getId().toString() },
        {   "maxSize",                  16 }
    };
    if (hasTexture && !cachedSourceId.empty())
    {
        previewCmd["knownSourceGuid"] = cachedSourceId;
        previewCmd["knownRevision"]   = cachedRevision;
    }

    nlohmann::json previewRes = getGatedDatabase().execute(previewCmd).toJson();
    if (previewRes.value("type", std::string()) != "GetTexturePreview")
    {
        return;
    }

    bool resHasTexture = previewRes.value("hasTexture", false);
    bool unchanged     = previewRes.value("unchanged", false);
    if (!resHasTexture)
    {
        hasTexture     = false;
        cachedSourceId = "";
        cachedRevision = 0;
        textureWidth   = 0;
        textureHeight  = 0;
        previewWidth   = 0;
        previewHeight  = 0;
        previewPixels.clear();
    }
    else if (!unchanged)
    {
        hasTexture     = true;
        cachedSourceId = previewRes.value("sourceGuid", std::string());
        cachedRevision = previewRes.value("revision", static_cast<size_t>(0));
        textureWidth   = previewRes.value("width", static_cast<uint32_t>(0));
        textureHeight  = previewRes.value("height", static_cast<uint32_t>(0));
        previewWidth   = previewRes.value("previewWidth", static_cast<uint32_t>(0));
        previewHeight  = previewRes.value("previewHeight", static_cast<uint32_t>(0));
        previewPixels.clear();
        if (previewRes.contains("pixels") && previewRes["pixels"].is_array())
        {
            previewPixels.reserve(previewRes["pixels"].size());
            for (const nlohmann::json& p : previewRes["pixels"])
            {
                previewPixels.push_back(p.get<uint32_t>());
            }
        }
    }

    if (hasTexture && previewWidth > 0 && previewHeight > 0 && previewPixels.size() >= static_cast<size_t>(previewWidth) * previewHeight)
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
                uint32_t packed = previewPixels[static_cast<size_t>(py) * previewWidth + px];
                ImU32    col    = IM_COL32(packed & 0xFFu, (packed >> 8) & 0xFFu, (packed >> 16) & 0xFFu, (packed >> 24) & 0xFFu);
                ImVec2   p0(origin.x + static_cast<float>(px) * cellW, origin.y + static_cast<float>(py) * cellH);
                ImVec2   p1(origin.x + static_cast<float>(px + 1) * cellW, origin.y + static_cast<float>(py + 1) * cellH);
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
