#include "Windows/ProjectExplorer/Cards/Resource/ColorTableAssetCard.h"

#include "CADacomb/Math/Interpolation/Color.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/ColorTable/ColorTableResource.h"

#include "Windows/Asset/ColorTableEditWindow.h"
#include "Windows/Windows.h"
#include <algorithm>

#include <algorithm>
#include <imgui.h>
#include <nlohmann/json.hpp>

ColorTableAssetCard::ColorTableAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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

void ColorTableAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* tableAsset = dynamic_cast<const ColorTableResource*>(readView.tryGetAsset(getId()));
    if (!tableAsset)
    {
        return;
    }

    const auto& colorTable = tableAsset->getColorTable();
    size_t      colorCount = colorTable.getSize();
    ImGui::TextDisabled("%zu colors", colorCount);

    size_t previewCount = std::min<size_t>(colorCount, 16);
    if (previewCount == 0)
    {
        return;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       swatch   = 10.0f;
    float       spacing  = 2.0f;

    for (size_t i = 0; i < previewCount; i++)
    {
        glm::vec4 srgb = colorTable.getColor(i).toSRGB();
        ImU32     u32  = ImGui::ColorConvertFloat4ToU32(ImVec4(srgb.r, srgb.g, srgb.b, 1.0f));
        ImVec2    pMin(origin.x + static_cast<float>(i) * (swatch + spacing), origin.y);
        ImVec2    pMax(pMin.x + swatch, pMin.y + swatch);
        drawList->AddRectFilled(pMin, pMax, u32, 2.0f);
    }

    ImGui::Dummy(ImVec2(static_cast<float>(previewCount) * (swatch + spacing), swatch + 2.0f));
}
