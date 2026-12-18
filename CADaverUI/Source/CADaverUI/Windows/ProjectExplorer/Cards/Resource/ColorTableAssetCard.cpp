#include "Windows/ProjectExplorer/Cards/Resource/ColorTableAssetCard.h"

#include "CADacomb/Interpolation/Color.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/ColorTableEditWindow.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>

ColorTableAssetCard::ColorTableAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

ColorTableAssetCard::~ColorTableAssetCard() {}

void ColorTableAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Palette..."))
    {
        windows.open("ColorTableEdit");
        auto editWindow = std::dynamic_pointer_cast<ColorTableEditWindow>(windows.get("ColorTableEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void ColorTableAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("ColorTableEdit");
    auto editWindow = std::dynamic_pointer_cast<ColorTableEditWindow>(windows.get("ColorTableEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string ColorTableAssetCard::getIcon() const
{
    return "ColorTableResource";
}

void ColorTableAssetCard::renderCustomBody()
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
        cachedRevision   = currentRevision;
        cachedColorCount = infoRes.contains("colorCount") ? infoRes["colorCount"].asSize() : 0;
        cachedSwatches.clear();

        Polyglot::Node res = getGatedDatabase().execute({
          {      "type",    "GetColorTable" },
          {   "version",                  1 },
          { "assetGuid", getId().toString() }
        });
        if (res.contains("type") && res["type"].asString() == "GetColorTable" && res.contains("colors") && res["colors"].isArray())
        {
            const std::vector<Polyglot::Node>& colorsArr = res["colors"].asArray();
            cachedColorCount                             = colorsArr.size();
            size_t maxPreview                            = std::min<size_t>(cachedColorCount, 16);
            cachedSwatches.reserve(maxPreview);
            for (size_t i = 0; i < maxPreview; i++)
            {
                CADacomb::Interpolation::Color color = CADacomb::Interpolation::Color::fromJson(colorsArr[i].toJson());
                glm::vec4                      srgb  = color.toSRGB();
                cachedSwatches.push_back(ImGui::ColorConvertFloat4ToU32(ImVec4(srgb.r, srgb.g, srgb.b, 1.0f)));
            }
        }
        hasCache = true;
    }

    ImGui::TextDisabled("%zu colors", cachedColorCount);

    if (cachedSwatches.empty())
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       swatch   = 10.0f;
    float       spacing  = 2.0f;

    for (size_t i = 0; i < cachedSwatches.size(); i++)
    {
        ImVec2 pMin(origin.x + static_cast<float>(i) * (swatch + spacing), origin.y);
        ImVec2 pMax(pMin.x + swatch, pMin.y + swatch);
        drawList->AddRectFilled(pMin, pMax, cachedSwatches[i], 2.0f);
    }

    ImGui::Dummy(ImVec2(static_cast<float>(cachedSwatches.size()) * (swatch + spacing), swatch + 2.0f));
}
