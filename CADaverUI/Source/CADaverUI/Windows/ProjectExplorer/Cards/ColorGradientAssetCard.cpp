#include "Windows/ProjectExplorer/Cards/ColorGradientAssetCard.h"

#include "CADacomb/Interpolation/ColorGradient.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/ColorGradientEditWindow.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <imgui.h>

ColorGradientAssetCard::ColorGradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

ColorGradientAssetCard::~ColorGradientAssetCard() {}

void ColorGradientAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Color Gradient..."))
    {
        windows.open("ColorGradientEdit");
        auto editWindow = std::dynamic_pointer_cast<ColorGradientEditWindow>(windows.get("ColorGradientEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void ColorGradientAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("ColorGradientEdit");
    auto editWindow = std::dynamic_pointer_cast<ColorGradientEditWindow>(windows.get("ColorGradientEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string ColorGradientAssetCard::getIcon() const
{
    return "ColorGradient";
}

void ColorGradientAssetCard::renderCustomBody()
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
        cachedRevision  = currentRevision;
        cachedStopCount = infoRes.contains("stopCount") ? infoRes["stopCount"].asSize() : 0;
        cachedColors.clear();

        Polyglot::Node res = getGatedDatabase().execute({
          {      "type", "GetColorGradient" },
          {   "version",                  1 },
          { "assetGuid", getId().toString() }
        });
        if (res.contains("type") && res["type"].asString() == "GetColorGradient")
        {
            CADacomb::Interpolation::ColorGradient grad;
            if (res.contains("interpolation"))
            {
                grad.setInterpolation(static_cast<CADacomb::Interpolation::InterpolationCurve>(res["interpolation"].asInt()));
            }
            if (res.contains("colorSpace"))
            {
                grad.setColorSpace(static_cast<CADacomb::Interpolation::ColorInterpolation>(res["colorSpace"].asInt()));
            }
            if (res.contains("stops") && res["stops"].isArray())
            {
                for (const Polyglot::Node& entry : res["stops"].asArray())
                {
                    grad.addStop(entry["position"].asDouble(), CADacomb::Interpolation::Color::fromJson(entry["color"].toJson()));
                }
            }

            cachedStopCount = grad.getStops().size();
            const int count = 48;
            cachedColors.reserve(static_cast<size_t>(count) + 1);
            for (int i = 0; i <= count; i++)
            {
                double    t    = static_cast<double>(i) / static_cast<double>(count);
                glm::vec4 srgb = grad.evaluate(t).toSRGB();
                cachedColors.push_back(ImGui::ColorConvertFloat4ToU32(ImVec4(srgb.r, srgb.g, srgb.b, 1.0f)));
            }
        }
        hasCache = true;
    }

    ImGui::TextDisabled("%zu stops", cachedStopCount);

    if (cachedColors.size() < 2)
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       width    = std::max(ImGui::GetContentRegionAvail().x - 8.0f, 80.0f);
    float       height   = 14.0f;
    size_t      slices   = cachedColors.size() - 1;

    for (size_t i = 0; i < slices; i++)
    {
        float x0 = origin.x + (static_cast<float>(i) / static_cast<float>(slices)) * width;
        float x1 = origin.x + (static_cast<float>(i + 1) / static_cast<float>(slices)) * width;
        drawList->AddRectFilledMultiColor(ImVec2(x0, origin.y), ImVec2(x1, origin.y + height), cachedColors[i], cachedColors[i + 1], cachedColors[i + 1], cachedColors[i]);
    }
    drawList->AddRect(origin, ImVec2(origin.x + width, origin.y + height), IM_COL32(75, 80, 95, 220), 2.0f);

    ImGui::Dummy(ImVec2(width, height + 2.0f));
}
