#include "Windows/ProjectExplorer/Cards/GradientAssetCard.h"

#include "CADacomb/Math/Interpolation/Gradient.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Windows/Asset/GradientEditWindow.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <imgui.h>

GradientAssetCard::GradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void GradientAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* gradAsset = dynamic_cast<const GradientAsset*>(readView.tryGetAsset(getId()));
    if (!gradAsset)
    {
        return;
    }

    const CADacomb::Interpolation::Gradient& grad      = gradAsset->getGradient();
    size_t                                   stopCount = grad.getStops().size();
    ImGui::TextDisabled("%zu stops", stopCount);

    const size_t        count  = 48;
    double              minVal = 0.0;
    double              maxVal = 0.0;
    std::vector<double> raw;
    raw.reserve(count);
    for (size_t i = 0; i < count; i++)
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

    double      span     = maxVal - minVal;
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       width    = std::max(ImGui::GetContentRegionAvail().x - 8.0f, 80.0f);
    float       height   = 22.0f;

    ImVec2 pMin(origin.x, origin.y);
    ImVec2 pMax(origin.x + width, origin.y + height);
    drawList->AddRectFilled(pMin, pMax, IM_COL32(20, 22, 28, 255), 3.0f);

    std::vector<ImVec2> points;
    points.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); i++)
    {
        float f    = static_cast<float>(i) / static_cast<float>(raw.size() - 1);
        float norm = static_cast<float>(std::clamp((span > 1e-6) ? ((raw[i] - minVal) / span) : 0.5, 0.0, 1.0));
        float px   = pMin.x + 2.0f + f * (width - 4.0f);
        float py   = pMax.y - 2.0f - norm * (height - 4.0f);
        points.push_back(ImVec2(px, py));
    }

    drawList->AddPolyline(points.data(), static_cast<int>(points.size()), IM_COL32(82, 200, 255, 255), ImDrawFlags_None, 1.75f);
    drawList->AddRect(pMin, pMax, IM_COL32(70, 76, 90, 220), 3.0f);

    ImGui::Dummy(ImVec2(width, height + 2.0f));
}
