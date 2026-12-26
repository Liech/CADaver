#include "Windows/ProjectExplorer/Cards/Geometry/CurveSdfAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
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

    const Polyglot::Node& data             = details.getData();
    size_t                linkedCurveCount = data.contains("linkedCurveCount") ? data["linkedCurveCount"].asSize() : 0;
    size_t                samplesPerCurve  = data.contains("samplesPerCurve") ? data["samplesPerCurve"].asSize() : 0;
    ImGui::TextDisabled("%zu curves | %zu samples", linkedCurveCount, samplesPerCurve);
}

void CurveSdfAssetCard::renderTooltipDetailRows(const Polyglot::Node& data) const
{
    if (data.contains("linkedCurveCount"))
    {
        ImGui::Text("Linked curves: %zu", data["linkedCurveCount"].asSize());
    }
    if (data.contains("samplesPerCurve"))
    {
        ImGui::Text("Samples per curve: %zu", data["samplesPerCurve"].asSize());
    }
    if (data.contains("expression"))
    {
        ImGui::TextDisabled("Expression:");
        ImGui::TextWrapped("%s", data["expression"].asString().c_str());
    }
}
