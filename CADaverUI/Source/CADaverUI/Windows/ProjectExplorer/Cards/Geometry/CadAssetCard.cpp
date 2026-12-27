#include "Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.h"

#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Cad/CadAsset.h"

#include "Windows/Conversion/Cad/CadToStlConversionModal.h"
#include "Windows/Conversion/Cad/CadToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"
#include <unordered_set>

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

void CadAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* cadAsset = dynamic_cast<const CadAsset*>(readView.tryGetAsset(getId()));
    if (!cadAsset)
    {
        return;
    }

    const std::vector<size_t>& faceIndices = cadAsset->getTriangleFaceIndices();
    std::unordered_set<size_t> uniqueFaces(faceIndices.begin(), faceIndices.end());
    size_t                     faceCount     = uniqueFaces.size();
    size_t                     triangleCount = faceIndices.empty() ? (cadAsset->getTriangulation().indices.size() / 3) : faceIndices.size();
    if (faceCount > 0)
    {
        ImGui::TextDisabled("%s faces | %s tris", CardTextFormatter::formatCount(faceCount).c_str(), CardTextFormatter::formatCount(triangleCount).c_str());
    }
    else
    {
        ImGui::TextDisabled("%s tris", CardTextFormatter::formatCount(triangleCount).c_str());
    }
}
