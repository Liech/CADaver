#include "Windows/ProjectExplorer/Cards/GradientAssetCard.h"

#include "CADacomb/Interpolation/Gradient.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/GradientEditWindow.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <imgui.h>

GradientAssetCard::GradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

GradientAssetCard::~GradientAssetCard() {}

void GradientAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Gradient..."))
    {
        windows.open("GradientEdit");
        auto editWindow = std::dynamic_pointer_cast<GradientEditWindow>(windows.get("GradientEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void GradientAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("GradientEdit");
    auto editWindow = std::dynamic_pointer_cast<GradientEditWindow>(windows.get("GradientEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string GradientAssetCard::getIcon() const
{
    return "Gradient";
}

void GradientAssetCard::renderCustomBody()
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
        cachedSamples.clear();

        Polyglot::Node res = getGatedDatabase().execute({
          {      "type",      "GetGradient" },
          {   "version",                  1 },
          { "assetGuid", getId().toString() }
        });
        if (res.contains("type") && res["type"].asString() == "GetGradient")
        {
            CADacomb::Interpolation::Gradient grad;
            if (res.contains("interpolation"))
            {
                grad.setInterpolation(static_cast<CADacomb::Interpolation::InterpolationCurve>(res["interpolation"].asInt()));
            }
            if (res.contains("stops") && res["stops"].isArray())
            {
                for (const Polyglot::Node& entry : res["stops"].asArray())
                {
                    grad.addStop(entry["position"].asDouble(), entry["value"].asDouble());
                }
            }

            cachedStopCount = grad.getStops().size();
            const int count = 48;
            cachedSamples.reserve(static_cast<size_t>(count));

            double              minVal = 0.0;
            double              maxVal = 0.0;
            std::vector<double> raw;
            raw.reserve(static_cast<size_t>(count));
            for (int i = 0; i < count; i++)
            {
                double t   = static_cast<double>(i) / static_cast<double>(count - 1);
                double val = grad.evaluate(t);
                raw.push_back(val);
                if (i == 0)
                {
                    minVal = val;
                    maxVal = val;
                }
                else
                {
                    minVal = std::min(minVal, val);
                    maxVal = std::max(maxVal, val);
                }
            }

            double span = maxVal - minVal;
            for (double val : raw)
            {
                float norm = (span > 1e-6) ? static_cast<float>((val - minVal) / span) : 0.5f;
                cachedSamples.push_back(std::clamp(norm, 0.0f, 1.0f));
            }
        }
        hasCache = true;
    }

    ImGui::TextDisabled("%zu stops", cachedStopCount);

    if (cachedSamples.size() < 2)
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       width    = std::max(ImGui::GetContentRegionAvail().x - 8.0f, 80.0f);
    float       height   = 22.0f;

    ImVec2 pMin(origin.x, origin.y);
    ImVec2 pMax(origin.x + width, origin.y + height);
    drawList->AddRectFilled(pMin, pMax, IM_COL32(20, 22, 28, 255), 3.0f);

    std::vector<ImVec2> points;
    points.reserve(cachedSamples.size());
    for (size_t i = 0; i < cachedSamples.size(); i++)
    {
        float f  = static_cast<float>(i) / static_cast<float>(cachedSamples.size() - 1);
        float px = pMin.x + 2.0f + f * (width - 4.0f);
        float py = pMax.y - 2.0f - cachedSamples[i] * (height - 4.0f);
        points.push_back(ImVec2(px, py));
    }

    drawList->AddPolyline(points.data(), static_cast<int>(points.size()), IM_COL32(82, 200, 255, 255), ImDrawFlags_None, 1.75f);
    drawList->AddRect(pMin, pMax, IM_COL32(70, 76, 90, 220), 3.0f);

    ImGui::Dummy(ImVec2(width, height + 2.0f));
}
