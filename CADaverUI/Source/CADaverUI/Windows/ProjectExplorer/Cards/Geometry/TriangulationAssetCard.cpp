#include "Windows/ProjectExplorer/Cards/Geometry/TriangulationAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/Conversion/Cad/ConvertStlToCadWindow.h"
#include "Windows/Conversion/Svo/StlToSvoConversionModal.h"
#include "Windows/Geometry/SimplifyMeshWindow.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

TriangulationAssetCard::TriangulationAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

TriangulationAssetCard::~TriangulationAssetCard() {}

void TriangulationAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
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

    if (ImGui::MenuItem("Simplify Mesh..."))
    {
        windows.open("SimplifyMesh");
        auto window = std::dynamic_pointer_cast<SimplifyMeshWindow>(windows.get("SimplifyMesh"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::BeginMenu("Converter"))
    {
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("StlToSvoConversion");
            auto modal = std::dynamic_pointer_cast<StlToSvoConversionModal>(windows.get("StlToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (from Clustering)..."))
        {
            windows.open("ConvertClusteringToCad");
            auto window = std::dynamic_pointer_cast<ConvertClusteringToCadWindow>(windows.get("ConvertClusteringToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("CAD (Naive)..."))
        {
            windows.open("ConvertStlToCad");
            auto window = std::dynamic_pointer_cast<ConvertStlToCadWindow>(windows.get("ConvertStlToCad"));
            if (window)
            {
                window->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void TriangulationAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string TriangulationAssetCard::getIcon() const
{
    return "Triangulation";
}

void TriangulationAssetCard::renderCustomBody()
{
    Polyglot::Node res = getGatedDatabase().execute({
      {      "type",     "GetAssetInfo" },
      {   "version",                  1 },
      { "assetGuid", getId().toString() }
    });
    if (!res.contains("type") || res["type"].asString() != "GetAssetInfo")
    {
        return;
    }

    if (res.contains("meshColor") && res["meshColor"].isArray() && res["meshColor"].asArray().size() >= 3)
    {
        const auto& col    = res["meshColor"].asArray();
        float       r      = col[0].asFloat();
        float       g      = col[1].asFloat();
        float       b      = col[2].asFloat();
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

    size_t triCount  = res.contains("triangleCount") ? res["triangleCount"].asSize() : 0;
    size_t vertCount = res.contains("vertexCount") ? res["vertexCount"].asSize() : 0;
    ImGui::TextDisabled("%s tris | %s verts", CardTextFormatter::formatCount(triCount).c_str(), CardTextFormatter::formatCount(vertCount).c_str());
}
