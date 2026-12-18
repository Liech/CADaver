#include "Windows/ProjectExplorer/Cards/Geometry/SdfAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/SdfEditWindow.h"
#include "Windows/Conversion/Sdf/SdfToStlConversionModal.h"
#include "Windows/Conversion/Sdf/SdfToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

SdfAssetCard::SdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

SdfAssetCard::~SdfAssetCard() {}

void SdfAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    const CADacomb::GUID& assetGuid = getId();

    if (ImGui::MenuItem("Edit SDF..."))
    {
        windows.open("SdfEdit");
        auto window = std::dynamic_pointer_cast<SdfEditWindow>(windows.get("SdfEdit"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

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
        if (ImGui::MenuItem("SVO..."))
        {
            windows.open("SdfToSvoConversion");
            auto modal = std::dynamic_pointer_cast<SdfToSvoConversionModal>(windows.get("SdfToSvoConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        if (ImGui::MenuItem("STL (SurfaceNets)..."))
        {
            windows.open("SdfToStlConversion");
            auto modal = std::dynamic_pointer_cast<SdfToStlConversionModal>(windows.get("SdfToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
            }
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
}

void SdfAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("SdfEdit");
    auto window = std::dynamic_pointer_cast<SdfEditWindow>(windows.get("SdfEdit"));
    if (window)
    {
        window->setTargetAsset(getId());
    }
}

std::string SdfAssetCard::getIcon() const
{
    return "Sdf";
}

void SdfAssetCard::renderCustomBody()
{
    size_t rev = getGatedDatabase().getStateRevision();
    if (rev != lastPreviewRevision)
    {
        cachedPreview.clear();
        nlohmann::json res = getGatedDatabase()
                               .execute({
                                 {      "type",       "GetSdfData" },
                                 {   "version",                  1 },
                                 { "assetGuid", getId().toString() }
        })
                               .toJson();
        if (res.value("type", std::string()) == "GetSdfData" && res.contains("sdf") && res["sdf"].contains("Formula") && res["sdf"]["Formula"].contains("Expression"))
        {
            std::string expr = res["sdf"]["Formula"]["Expression"].get<std::string>();
            cachedPreview    = CardTextFormatter::formatSingleLinePreview(expr, 48);
        }
        lastPreviewRevision = rev;
    }

    if (!cachedPreview.empty())
    {
        ImGui::TextDisabled("%s", cachedPreview.c_str());
    }
}
