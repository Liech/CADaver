#include "Windows/ProjectExplorer/Cards/ColorGradientAssetCard.h"

#include "CADacomb/Math/Interpolation/ColorGradient.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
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
    std::optional<AssetSnapshot> assetSnap = getSnapshot().findAsset(getId());
    if (!assetSnap.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data      = details.getData();
    size_t                stopCount = data.contains("stopCount") ? data["stopCount"].asSize() : 0;
    ImGui::TextDisabled("%zu stops", stopCount);

    if (!data.contains("previewColors") || !data["previewColors"].isArray())
    {
        return;
    }

    const std::vector<Polyglot::Node>& colors = data["previewColors"].asArray();
    if (colors.size() < 2)
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       width    = std::max(ImGui::GetContentRegionAvail().x - 8.0f, 80.0f);
    float       height   = 14.0f;
    size_t      slices   = colors.size() - 1;

    for (size_t i = 0; i < slices; i++)
    {
        const auto& c0 = colors[i].asArray();
        const auto& c1 = colors[i + 1].asArray();
        ImU32       u0 = ImGui::ColorConvertFloat4ToU32(ImVec4(c0[0].asFloat(), c0[1].asFloat(), c0[2].asFloat(), 1.0f));
        ImU32       u1 = ImGui::ColorConvertFloat4ToU32(ImVec4(c1[0].asFloat(), c1[1].asFloat(), c1[2].asFloat(), 1.0f));
        float       x0 = origin.x + (static_cast<float>(i) / static_cast<float>(slices)) * width;
        float       x1 = origin.x + (static_cast<float>(i + 1) / static_cast<float>(slices)) * width;
        drawList->AddRectFilledMultiColor(ImVec2(x0, origin.y), ImVec2(x1, origin.y + height), u0, u1, u1, u0);
    }
    drawList->AddRect(origin, ImVec2(origin.x + width, origin.y + height), IM_COL32(75, 80, 95, 220), 2.0f);

    ImGui::Dummy(ImVec2(width, height + 2.0f));
}
