#include "Windows/ProjectExplorer/Cards/Resource/ColorTableAssetCard.h"

#include "CADacomb/Math/Interpolation/Color.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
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

    const Polyglot::Node& data       = details.getData();
    size_t                colorCount = data.contains("colorCount") ? data["colorCount"].asSize() : 0;
    ImGui::TextDisabled("%zu colors", colorCount);

    if (!data.contains("previewSwatches") || !data["previewSwatches"].isArray())
    {
        return;
    }

    const std::vector<Polyglot::Node>& swatches = data["previewSwatches"].asArray();
    if (swatches.empty())
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       swatch   = 10.0f;
    float       spacing  = 2.0f;

    for (size_t i = 0; i < swatches.size(); i++)
    {
        const auto& col = swatches[i].asArray();
        ImU32       u32 = ImGui::ColorConvertFloat4ToU32(ImVec4(col[0].asFloat(), col[1].asFloat(), col[2].asFloat(), 1.0f));
        ImVec2      pMin(origin.x + static_cast<float>(i) * (swatch + spacing), origin.y);
        ImVec2      pMax(pMin.x + swatch, pMin.y + swatch);
        drawList->AddRectFilled(pMin, pMax, u32, 2.0f);
    }

    ImGui::Dummy(ImVec2(static_cast<float>(swatches.size()) * (swatch + spacing), swatch + 2.0f));
}
