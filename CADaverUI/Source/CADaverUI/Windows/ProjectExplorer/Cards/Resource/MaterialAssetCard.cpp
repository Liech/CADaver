#include "Windows/ProjectExplorer/Cards/Resource/MaterialAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Windows/Asset/Material/MaterialEditWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>

MaterialAssetCard::MaterialAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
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

void MaterialAssetCard::renderCustomBody()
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

    const Polyglot::Node& data  = details.getData();
    int                   index = data.contains("index") ? data["index"].asInt() : 1;

    float r = 0.75f;
    float g = 0.78f;
    float b = 0.82f;
    if (data.contains("color") && data["color"].isArray())
    {
        const std::vector<Polyglot::Node>& col = data["color"].asArray();
        if (col.size() >= 3)
        {
            r = col[0].asFloat();
            g = col[1].asFloat();
            b = col[2].asFloat();
        }
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2      origin   = ImGui::GetCursorScreenPos();
    float       swatch   = 12.0f;
    ImU32       u32      = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 1.0f));
    drawList->AddRectFilled(origin, ImVec2(origin.x + swatch, origin.y + swatch), u32, 2.0f);
    drawList->AddRect(origin, ImVec2(origin.x + swatch, origin.y + swatch), IM_COL32(255, 255, 255, 90), 2.0f);
    ImGui::Dummy(ImVec2(swatch, swatch));
    ImGui::SameLine();
    ImGui::TextDisabled("Index %d", index);
}
