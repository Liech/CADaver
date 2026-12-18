#include "Windows/ProjectExplorer/Cards/Geometry/CurveSdfAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Asset/CurveSdfEditWindow.h"
#include "Windows/Conversion/Sdf/SdfToStlConversionModal.h"
#include "Windows/Conversion/Sdf/SdfToSvoConversionModal.h"
#include "Windows/IO/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>
#include <memory>

CurveSdfAssetCard::CurveSdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

CurveSdfAssetCard::~CurveSdfAssetCard() {}

void CurveSdfAssetCard::renderContextMenuItems(GatedDatabase&, Windows& windows) const
{
    const CADacomb::GUID& assetGuid = getId();

    if (ImGui::MenuItem("Edit Curve SDF..."))
    {
        windows.open("CurveSdfEdit");
        auto window = std::dynamic_pointer_cast<CurveSdfEditWindow>(windows.get("CurveSdfEdit"));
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

void CurveSdfAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("CurveSdfEdit");
    auto window = std::dynamic_pointer_cast<CurveSdfEditWindow>(windows.get("CurveSdfEdit"));
    if (window)
    {
        window->setTargetAsset(getId());
    }
}

std::string CurveSdfAssetCard::getIcon() const
{
    return "Sdf";
}

void CurveSdfAssetCard::renderCustomBody()
{
    size_t rev = getGatedDatabase().getStateRevision();
    if (rev != lastPreviewRevision)
    {
        cachedPreview.clear();
        Polyglot::Node res = getGatedDatabase().execute({
          {      "type",      "GetCurveSdf" },
          {   "version",                  1 },
          { "assetGuid", getId().toString() }
        });
        if (res.contains("type") && res["type"].asString() == "GetCurveSdf")
        {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "%zu curves | %zu samples", res["linkedCurveCount"].asSize(), res["samplesPerCurve"].asSize());
            cachedPreview = buf;
        }
        lastPreviewRevision = rev;
    }

    if (!cachedPreview.empty())
    {
        ImGui::TextDisabled("%s", cachedPreview.c_str());
    }
}
