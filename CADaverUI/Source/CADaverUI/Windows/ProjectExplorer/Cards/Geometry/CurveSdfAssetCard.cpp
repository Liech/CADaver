#include "Windows/ProjectExplorer/Cards/Geometry/CurveSdfAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Windows/Asset/CurveSdfEditWindow.h"
#include "Windows/Conversion/SdfToStlConversionModal.h"
#include "Windows/Conversion/SdfToSvoConversionModal.h"
#include "Windows/SaveAssetWindow.h"
#include "Windows/Windows.h"

#include <cstdio>
#include <imgui.h>
#include <memory>

CurveSdfAssetCard::CurveSdfAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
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
            window->setContextRegion(getContextRegion());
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
                modal->setContextRegion(getContextRegion());
            }
        }
        if (ImGui::MenuItem("STL (SurfaceNets)..."))
        {
            windows.open("SdfToStlConversion");
            auto modal = std::dynamic_pointer_cast<SdfToStlConversionModal>(windows.get("SdfToStlConversion"));
            if (modal)
            {
                modal->setTargetAsset(assetGuid);
                modal->setContextRegion(getContextRegion());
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

void CurveSdfAssetCard::renderCustomBody(const ProjectReadView& readView)
{
    const auto* curveSdf = dynamic_cast<const CurveSdfResource*>(readView.tryGetAsset(getId()));
    if (!curveSdf)
    {
        return;
    }

    size_t linkedCurveCount = curveSdf->countLinkedCurves(readView.getProject());
    size_t samplesPerCurve  = curveSdf->getSamplesPerCurve();
    ImGui::TextDisabled("%zu curves | %zu samples", linkedCurveCount, samplesPerCurve);
}

void CurveSdfAssetCard::renderTooltipDetailRows(const ProjectReadView& readView) const
{
    const auto* curveSdf = dynamic_cast<const CurveSdfResource*>(readView.tryGetAsset(getId()));
    if (!curveSdf)
    {
        return;
    }

    ImGui::Separator();
    ImGui::TextDisabled("Live details");
    ImGui::Text("Linked curves: %zu", curveSdf->countLinkedCurves(readView.getProject()));
    ImGui::Text("Samples per curve: %zu", curveSdf->getSamplesPerCurve());
    const std::string& expr = curveSdf->getFormula().getExpression();
    if (!expr.empty())
    {
        ImGui::TextDisabled("Expression:");
        ImGui::TextWrapped("%s", expr.c_str());
    }
}
