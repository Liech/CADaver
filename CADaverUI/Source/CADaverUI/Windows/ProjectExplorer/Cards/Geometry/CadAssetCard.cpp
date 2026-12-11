#include "Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Conversion/Cad/CadToStlConversionModal.h"
#include "Windows/Conversion/Cad/CadToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

CadAssetCard::CadAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

CadAssetCard::~CadAssetCard() {}

void CadAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    const CADacomb::GUID& assetGuid = getId();

    if (ImGui::MenuItem("Save..."))
    {
        windows.open("SaveAsset");
        auto window = std::dynamic_pointer_cast<SaveAssetWindow>(windows.get("SaveAsset"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("STL..."))
        {
            windows.open("CadToStlConversion");
            auto modal = std::dynamic_pointer_cast<CadToStlConversionModal>(windows.get("CadToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("CadToSvoConversion");
            auto modal = std::dynamic_pointer_cast<CadToSvoConversionModal>(windows.get("CadToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void CadAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string CadAssetCard::getIcon() const
{
    return "Cad";
}

void CadAssetCard::renderCustomBody()
{
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {      "type",     "GetAssetInfo" },
                             {   "version",                  1 },
                             { "assetGuid", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetAssetInfo")
    {
        return;
    }

    if (res.contains("meshColor") && res["meshColor"].is_array() && res["meshColor"].size() >= 3)
    {
        float       r      = res["meshColor"][0].get<float>();
        float       g      = res["meshColor"][1].get<float>();
        float       b      = res["meshColor"][2].get<float>();
        float       swatch = 10.0f;
        float       lineH  = ImGui::GetTextLineHeight();
        ImVec2      pos    = ImGui::GetCursorScreenPos();
        ImVec2      p0(pos.x, pos.y + (lineH - swatch) * 0.5f);
        ImVec2      p1(p0.x + swatch, p0.y + swatch);
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(p0, p1, ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 1.0f)), 2.0f);
        drawList->AddRect(p0, p1, IM_COL32(180, 185, 195, 160), 2.0f);
        ImGui::Dummy(ImVec2(swatch, lineH));
        ImGui::SameLine(0.0f, 5.0f);
    }

    size_t faceCount     = res.value("faceCount", static_cast<size_t>(0));
    size_t triangleCount = res.value("triangleCount", static_cast<size_t>(0));
    if (faceCount > 0)
    {
        ImGui::TextDisabled("%s faces | %s tris", CardTextFormatter::formatCount(faceCount).c_str(), CardTextFormatter::formatCount(triangleCount).c_str());
    }
    else
    {
        ImGui::TextDisabled("%s tris", CardTextFormatter::formatCount(triangleCount).c_str());
    }
}
