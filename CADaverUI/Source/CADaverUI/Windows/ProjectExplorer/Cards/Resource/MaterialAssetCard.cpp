#include "Windows/ProjectExplorer/Cards/Resource/MaterialAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Resources/Material/MaterialResource.h"
#include "Windows/Asset/Specialized/MaterialEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

MaterialAssetCard::MaterialAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

MaterialAssetCard::~MaterialAssetCard() {}

void MaterialAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    if (ImGui::MenuItem("Edit Material..."))
    {
        windows.open("MaterialEdit");
        auto editWindow = std::dynamic_pointer_cast<MaterialEditWindow>(windows.get("MaterialEdit"));
        if (editWindow)
        {
            editWindow->setTarget(getId());
        }
    }
    ImGui::Separator();
}

void MaterialAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("MaterialEdit");
    auto editWindow = std::dynamic_pointer_cast<MaterialEditWindow>(windows.get("MaterialEdit"));
    if (editWindow)
    {
        editWindow->setTarget(getId());
    }
}

std::string MaterialAssetCard::getIcon() const
{
    return "MaterialResource";
}

void MaterialAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* material = dynamic_cast<const MaterialResource*>(readView.tryGetAsset(getId()));
    if (!material)
    {
        return;
    }

    int              index = static_cast<int>(material->getIndex());
    const glm::vec3& color = material->getColor();

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       swatch   = 12.0f;
    ImU32       u32      = ImGui::ColorConvertFloat4ToU32(ImVec4(color.r, color.g, color.b, 1.0f));
    drawList->AddRectFilled(origin, ImVec2(origin.x + swatch, origin.y + swatch), u32, 2.0f);
    drawList->AddRect(origin, ImVec2(origin.x + swatch, origin.y + swatch), IM_COL32(255, 255, 255, 90), 2.0f);
    ImGui::Dummy(ImVec2(swatch, swatch));
    ImGui::SameLine();
    ImGui::TextDisabled("Index %d", index);
}
