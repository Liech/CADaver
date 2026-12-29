#include "Windows/ProjectExplorer/Cards/TextureAssetCard.h"

#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Texture/IO/TexturePreviewHelper.h"
#include "Resources/Texture/TextureAsset.h"
#include "Resources/Texture/TextureResource.h"
#include "Windows/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

TextureAssetCard::TextureAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void TextureAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* texAsset = dynamic_cast<const TextureAsset*>(readView.tryGetAsset(getId()));
    if (!texAsset)
    {
        return;
    }

    double                                 worldWidth    = texAsset->getWorldSize().x;
    double                                 worldHeight   = texAsset->getWorldSize().y;
    std::shared_ptr<const TextureResource> linkedTexture = readView.getProject().getLinkedTexture(getId());
    Polyglot::Node                         data;
    TexturePreviewHelper::populate(linkedTexture.get(), data);

    bool     hasTexture    = data.contains("hasTexture") && data["hasTexture"].asBool();
    uint32_t textureWidth  = data.contains("width") ? static_cast<uint32_t>(data["width"].asInt()) : 0u;
    uint32_t textureHeight = data.contains("height") ? static_cast<uint32_t>(data["height"].asInt()) : 0u;
    uint32_t previewWidth  = data.contains("previewWidth") ? static_cast<uint32_t>(data["previewWidth"].asInt()) : 0u;
    uint32_t previewHeight = data.contains("previewHeight") ? static_cast<uint32_t>(data["previewHeight"].asInt()) : 0u;

    if (hasTexture && previewWidth > 0 && previewHeight > 0 && data.contains("pixels") && data["pixels"].isBinary())
    {
        const std::vector<uint8_t>& previewPixels = data["pixels"].asBinary();
        if (previewPixels.size() >= static_cast<size_t>(previewWidth) * previewHeight * 4)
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
    }

    if (hasTexture)
    {
        ImGui::TextDisabled("%u x %u | %.2g x %.2g", textureWidth, textureHeight, worldWidth, worldHeight);
    }
    else
    {
        ImGui::TextDisabled("%.2g x %.2g | no texture", worldWidth, worldHeight);
    }
}
