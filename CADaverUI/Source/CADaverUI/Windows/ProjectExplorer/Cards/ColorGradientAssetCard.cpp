#include "Windows/ProjectExplorer/Cards/ColorGradientAssetCard.h"

#include "CADacomb/Math/Interpolation/ColorGradient.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Gradient/ColorGradientAsset.h"
#include "Windows/Asset/ColorGradientEditWindow.h"
#include "Windows/Windows.h"

#include <algorithm>
#include <imgui.h>

ColorGradientAssetCard::ColorGradientAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void ColorGradientAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* gradAsset = dynamic_cast<const ColorGradientAsset*>(readView.tryGetAsset(getId()));
    if (!gradAsset)
    {
        return;
    }

    const CADacomb::Interpolation::ColorGradient& grad      = gradAsset->getColorGradient();
    size_t                                        stopCount = grad.getStops().size();
    ImGui::TextDisabled("%zu stops", stopCount);

    const size_t slices   = 48;
    ImDrawList*  drawList = ImGui::GetWindowDrawList();
    ImVec2       origin   = ImGui::GetCursorScreenPos();
    float        width    = std::max(ImGui::GetContentRegionAvail().x - 8.0f, 80.0f);
    float        height   = 14.0f;

    glm::vec4 prevSrgb = grad.evaluate(0.0).toSRGB();
    ImU32     u0       = ImGui::ColorConvertFloat4ToU32(ImVec4(prevSrgb.r, prevSrgb.g, prevSrgb.b, 1.0f));
    for (size_t i = 0; i < slices; i++)
    {
        double    t1   = static_cast<double>(i + 1) / static_cast<double>(slices);
        glm::vec4 srgb = grad.evaluate(t1).toSRGB();
        ImU32     u1   = ImGui::ColorConvertFloat4ToU32(ImVec4(srgb.r, srgb.g, srgb.b, 1.0f));
        float     x0   = origin.x + (static_cast<float>(i) / static_cast<float>(slices)) * width;
        float     x1   = origin.x + (static_cast<float>(i + 1) / static_cast<float>(slices)) * width;
        drawList->AddRectFilledMultiColor(ImVec2(x0, origin.y), ImVec2(x1, origin.y + height), u0, u1, u1, u0);
        u0 = u1;
    }
    drawList->AddRect(origin, ImVec2(origin.x + width, origin.y + height), IM_COL32(75, 80, 95, 220), 2.0f);

    ImGui::Dummy(ImVec2(width, height + 2.0f));
}
