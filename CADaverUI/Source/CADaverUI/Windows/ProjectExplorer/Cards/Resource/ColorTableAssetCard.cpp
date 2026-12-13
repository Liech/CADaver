#include "Windows/ProjectExplorer/Cards/Resource/ColorTableAssetCard.h"

#include "CADacomb/Interpolation/Color.h"
#include "Execution/GatedDatabase.h"

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>

ColorTableAssetCard::ColorTableAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

ColorTableAssetCard::~ColorTableAssetCard() {}

void ColorTableAssetCard::renderContextMenuItems(GatedDatabase&, Windows&) const {}

void ColorTableAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string ColorTableAssetCard::getIcon() const
{
    return "ColorTableResource";
}

void ColorTableAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {      "type",    "GetColorTable" },
                             {   "version",                  1 },
                             { "assetGuid", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetColorTable" || !res.contains("colors") || !res.at("colors").is_array())
    {
        return;
    }

    const nlohmann::json& colorsJson = res.at("colors");
    ImGui::TextDisabled("%zu colors", colorsJson.size());

    size_t maxPreview = std::min<size_t>(colorsJson.size(), 16);
    if (maxPreview == 0)
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       swatch   = 10.0f;
    float       spacing  = 2.0f;

    for (size_t i = 0; i < maxPreview; i++)
    {
        CADacomb::Interpolation::Color color = CADacomb::Interpolation::Color::fromJson(colorsJson.at(i));
        glm::vec4                      srgb  = color.toSRGB();
        ImU32                          col   = ImGui::ColorConvertFloat4ToU32(ImVec4(srgb.r, srgb.g, srgb.b, 1.0f));
        ImVec2                         pMin(origin.x + static_cast<float>(i) * (swatch + spacing), origin.y);
        ImVec2                         pMax(pMin.x + swatch, pMin.y + swatch);
        drawList->AddRectFilled(pMin, pMax, col, 2.0f);
    }

    ImGui::Dummy(ImVec2(static_cast<float>(maxPreview) * (swatch + spacing), swatch + 2.0f));
}
